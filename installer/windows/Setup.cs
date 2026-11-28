// SPDX-License-Identifier: GPL-3.0-only
// REPRINT 0.2.0 self-contained installer; .NET Framework 4.8, Windows 10/11 x64.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Text;
using System.Windows.Forms;
using System.Xml.Linq;
using Microsoft.Win32;
[assembly: AssemblyTitle("REPRINT Setup")]
[assembly: AssemblyProduct("REPRINT")]
[assembly: AssemblyDescription("REPRINT tape generation effect setup")]
[assembly: AssemblyVersion("0.2.0.0")]
[assembly: AssemblyFileVersion("0.2.0.0")]
namespace ReprintSetup {
    static class InstallEngine {
        public const string ProductKey="Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\REPRINT";
        public static string Exe { get {return Assembly.GetExecutingAssembly().Location;} }
        static string Hash(byte[] bytes) {using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-","").ToLowerInvariant();}
        static Stream Resource(string name) {var s=Assembly.GetExecutingAssembly().GetManifestResourceStream(name);if(s==null)throw new IOException("Missing installer resource: "+name);return s;}
        public static Image Panel() {using(var s=Resource("panel.png"))return new Bitmap(Image.FromStream(s));}
        static void GuardRoot(string root) {
            root=Path.GetFullPath(root);
            if(root.TrimEnd(Path.DirectorySeparatorChar)==Path.GetPathRoot(root).TrimEnd(Path.DirectorySeparatorChar))throw new IOException("Choose a product folder, not a drive root.");
            var dir=new DirectoryInfo(root);
            while(dir!=null){if(dir.Exists&&(dir.Attributes&FileAttributes.ReparsePoint)!=0)throw new IOException("Installation through junctions or symbolic links is not supported.");dir=dir.Parent;}
        }
        public static string SafeFile(string root,string relative) {
            GuardRoot(root);
            if(Path.IsPathRooted(relative)||relative.Contains("..")||relative.Contains(":"))throw new IOException("Unsafe payload path.");
            var full=Path.GetFullPath(Path.Combine(root,relative.Replace('/',Path.DirectorySeparatorChar)));
            if(!full.StartsWith(Path.GetFullPath(root).TrimEnd('\\')+"\\",StringComparison.OrdinalIgnoreCase))throw new IOException("Payload escaped destination.");
            GuardRoot(Path.GetDirectoryName(full));return full;
        }
        public static Dictionary<string,byte[]> VerifyPayload() {
            var result=new Dictionary<string,byte[]>();XDocument manifest;
            using(var s=Resource("payload-manifest.xml"))manifest=XDocument.Load(s);
            using(var s=Resource("payload.zip"))using(var zip=new ZipArchive(s,ZipArchiveMode.Read)) {
                if(zip.Entries.Count!=manifest.Root.Elements("file").CountFast())throw new IOException("Payload entry count mismatch.");
                foreach(var e in zip.Entries) {
                    if(!(e.FullName.StartsWith("plugin/REPRINT.vst3/",StringComparison.Ordinal)||e.FullName=="app/REPRINT.exe"||e.FullName.StartsWith("docs/",StringComparison.Ordinal)))throw new IOException("Unexpected payload entry.");
                    SafeFile(Path.Combine(Path.GetTempPath(),"REPRINT-validation"),e.FullName);
                    using(var input=e.Open())using(var memory=new MemoryStream()){input.CopyTo(memory);var bytes=memory.ToArray();
                        XElement record=null;foreach(var f in manifest.Root.Elements("file"))if((string)f.Attribute("name")==e.FullName)record=f;
                        if(record==null||Hash(bytes)!=(string)record.Attribute("sha256"))throw new IOException("Payload checksum failed: "+e.FullName);
                        result.Add(e.FullName,bytes);
                    }
                }
            }return result;
        }
        public static void Install(string appRoot,string vstRoot,bool vst,bool standalone,bool allUsers,bool test,bool desktop=false) {
            appRoot=Path.GetFullPath(appRoot);vstRoot=Path.GetFullPath(vstRoot);GuardRoot(appRoot);GuardRoot(vstRoot);
            var files=VerifyPayload();var records=new List<XElement>();var prior=new Dictionary<string,byte[]>();var written=new List<string>();
            try {
                foreach(var item in files) {
                    string path;
                    if(item.Key.StartsWith("plugin/")){if(!vst)continue;path=SafeFile(vstRoot,item.Key.Substring(7));}
                    else if(item.Key.StartsWith("app/")){if(!standalone)continue;path=SafeFile(appRoot,item.Key.Substring(4));}
                    else path=SafeFile(appRoot,item.Key);
                    prior[path]=File.Exists(path)?File.ReadAllBytes(path):null;
                    if(File.Exists(path)&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new IOException("Cannot overwrite a symbolic link.");
                    Directory.CreateDirectory(Path.GetDirectoryName(path));File.WriteAllBytes(path,item.Value);written.Add(path);
                    records.Add(new XElement("file",new XAttribute("path",path),new XAttribute("sha256",Hash(item.Value))));
                }
                // Same executable supplies the uninstaller; full GPL source is in docs.
                if(!test) {
                    var self=SafeFile(appRoot,"REPRINT-Setup.exe");prior[self]=File.Exists(self)?File.ReadAllBytes(self):null;
                    File.Copy(Exe,self,true);written.Add(self);records.Add(new XElement("file",new XAttribute("path",self),new XAttribute("sha256",Hash(File.ReadAllBytes(self)))));
                }
                Directory.CreateDirectory(appRoot);
                string marker=Path.Combine(appRoot,"install-manifest.xml");
                XElement desktopRecord=null;
                if(File.Exists(marker)) {
                    var old=XDocument.Load(marker);
                    if(old.Root.Name!="reprint-install"||(string)old.Root.Attribute("product")!="REPRINT")throw new IOException("Existing installation manifest is not REPRINT.");
                    desktopRecord=old.Root.Element("desktop");
                    foreach(var oldFile in old.Root.Elements("file")) {
                        string path=Path.GetFullPath((string)oldFile.Attribute("path"));
                        if(!path.StartsWith(appRoot+"\\",StringComparison.OrdinalIgnoreCase)&&!path.StartsWith(Path.Combine(vstRoot,"REPRINT.vst3")+"\\",StringComparison.OrdinalIgnoreCase))continue;
                        bool replaced=false;foreach(var file in records)if(string.Equals((string)file.Attribute("path"),path,StringComparison.OrdinalIgnoreCase))replaced=true;
                        if(!replaced&&File.Exists(path))records.Add(new XElement(oldFile));
                    }
                }
                if(standalone&&desktop) {
                    string link=DesktopLink(appRoot,allUsers,test);
                    if(!File.Exists(link)) {
                        Directory.CreateDirectory(Path.GetDirectoryName(link));
                        prior[link]=null;written.Add(link);
                        Shortcut(link,Path.Combine(appRoot,"REPRINT.exe"),"");
                        desktopRecord=new XElement("desktop",new XAttribute("sha256",Hash(File.ReadAllBytes(link))));
                    }
                }
                new XDocument(new XElement("reprint-install",new XAttribute("product","REPRINT"),new XAttribute("version","0.2.0"),new XAttribute("appRoot",appRoot),new XAttribute("vstRoot",vstRoot),new XAttribute("allUsers",allUsers),records,desktopRecord)).Save(marker);
                if(!test) {
                    var hive=allUsers?Registry.LocalMachine:Registry.CurrentUser;
                    using(var reg=hive.CreateSubKey(ProductKey)) {
                        reg.SetValue("DisplayName","REPRINT");reg.SetValue("DisplayVersion","0.2.0");reg.SetValue("Publisher","Magnetic Memory Project");
                        reg.SetValue("InstallLocation",appRoot);reg.SetValue("DisplayIcon",Path.Combine(appRoot,"REPRINT-Setup.exe"));
                        reg.SetValue("UninstallString","\""+Path.Combine(appRoot,"REPRINT-Setup.exe")+"\" --uninstall \""+appRoot+"\"");
                        reg.SetValue("NoModify",1,RegistryValueKind.DWord);reg.SetValue("NoRepair",1,RegistryValueKind.DWord);
                    }
                    var menu=Path.Combine(Environment.GetFolderPath(allUsers?Environment.SpecialFolder.CommonPrograms:Environment.SpecialFolder.Programs),"REPRINT");Directory.CreateDirectory(menu);
                    if(standalone)Shortcut(Path.Combine(menu,"REPRINT.lnk"),Path.Combine(appRoot,"REPRINT.exe"),"");
                    Shortcut(Path.Combine(menu,"Uninstall REPRINT.lnk"),Path.Combine(appRoot,"REPRINT-Setup.exe"),"--uninstall \""+appRoot+"\"");
                    Shortcut(Path.Combine(menu,"REPRINT Guide.lnk"),Path.Combine(appRoot,"docs","README.md"),"");
                }
            }catch {
                foreach(var path in written){if(prior[path]==null){if(File.Exists(path))File.Delete(path);}else File.WriteAllBytes(path,prior[path]);}
                throw;
            }
        }
        static string DesktopLink(string appRoot,bool allUsers,bool test) {
            var desktop=test?Path.Combine(Path.GetDirectoryName(appRoot),"Desktop"):Environment.GetFolderPath(allUsers?Environment.SpecialFolder.CommonDesktopDirectory:Environment.SpecialFolder.DesktopDirectory);
            if(string.IsNullOrEmpty(desktop))throw new IOException("Windows could not locate the desktop folder.");
            return SafeFile(desktop,"REPRINT.lnk");
        }
        static void Shortcut(string path,string target,string args) {
            var shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
            dynamic link=shell.GetType().InvokeMember("CreateShortcut",BindingFlags.InvokeMethod,null,shell,new object[]{path});
            link.TargetPath=target;link.Arguments=args;link.IconLocation=Path.Combine(Path.GetDirectoryName(path),"..","..","REPRINT","REPRINT-Setup.exe");
            if(target.EndsWith(".exe",StringComparison.OrdinalIgnoreCase))link.IconLocation=target+",0";
            link.Save();
        }
        public static void Uninstall(string appRoot,bool test) {
            appRoot=Path.GetFullPath(appRoot);GuardRoot(appRoot);var marker=Path.Combine(appRoot,"install-manifest.xml");
            var doc=XDocument.Load(marker);if(doc.Root.Name!="reprint-install"||(string)doc.Root.Attribute("product")!="REPRINT"||Path.GetFullPath((string)doc.Root.Attribute("appRoot"))!=appRoot)throw new IOException("This folder is not a REPRINT installation.");
            string vstRoot=(string)doc.Root.Attribute("vstRoot");GuardRoot(vstRoot);bool allUsers=(bool)doc.Root.Attribute("allUsers");
            var folders=new List<string>();int retained=0;
            foreach(var f in doc.Root.Elements("file")) {
                string path=Path.GetFullPath((string)f.Attribute("path"));
                bool inApp=path.StartsWith(appRoot+"\\",StringComparison.OrdinalIgnoreCase),inVst=path.StartsWith(Path.Combine(vstRoot,"REPRINT.vst3")+"\\",StringComparison.OrdinalIgnoreCase);
                if(!inApp&&!inVst)throw new IOException("Uninstall manifest escaped the product directories.");GuardRoot(Path.GetDirectoryName(path));
                if(File.Exists(path)) {if(Hash(File.ReadAllBytes(path))==(string)f.Attribute("sha256"))File.Delete(path);else retained++;}
                folders.Add(Path.GetDirectoryName(path));
            }
            var desktopRecord=doc.Root.Element("desktop");
            if(desktopRecord!=null) {
                var link=DesktopLink(appRoot,allUsers,test);
                if(File.Exists(link)&&Hash(File.ReadAllBytes(link))==(string)desktopRecord.Attribute("sha256"))File.Delete(link);
            }
            File.Delete(marker);
            folders.Sort((a,b)=>b.Length.CompareTo(a.Length));
            foreach(var dir in folders)RemoveEmptyParents(dir,appRoot,Path.Combine(vstRoot,"REPRINT.vst3"));
            if(!test) {
                (allUsers?Registry.LocalMachine:Registry.CurrentUser).DeleteSubKeyTree(ProductKey,false);
                var menu=Path.Combine(Environment.GetFolderPath(allUsers?Environment.SpecialFolder.CommonPrograms:Environment.SpecialFolder.Programs),"REPRINT");
                foreach(var name in new[]{"REPRINT.lnk","Uninstall REPRINT.lnk","REPRINT Guide.lnk"}) {var path=Path.Combine(menu,name);if(File.Exists(path))File.Delete(path);}
                if(Directory.Exists(menu)&&Directory.GetFileSystemEntries(menu).Length==0)Directory.Delete(menu);
            }
            if(retained>0&&!test)MessageBox.Show("REPRINT was removed. "+retained+" modified files were kept.","REPRINT");
        }
        static void RemoveEmptyParents(string dir,string appRoot,string pluginRoot) {
            while(dir!=null&&(dir==appRoot||dir.StartsWith(appRoot+"\\",StringComparison.OrdinalIgnoreCase)||dir==pluginRoot||dir.StartsWith(pluginRoot+"\\",StringComparison.OrdinalIgnoreCase))) {
                if(!Directory.Exists(dir)||Directory.GetFileSystemEntries(dir).Length!=0)break;
                Directory.Delete(dir);dir=Path.GetDirectoryName(dir);
            }
        }
        public static bool Admin() {using(var id=WindowsIdentity.GetCurrent())return new WindowsPrincipal(id).IsInRole(WindowsBuiltInRole.Administrator);}
        static int CountFast(this IEnumerable<XElement> items){int n=0;foreach(var unused in items)n++;return n;}
    }
    class SetupWindow:Form {
        CheckBox vst=new CheckBox(), standalone=new CheckBox(), allUsers=new CheckBox(), desktop=new CheckBox();
        TextBox folder=new TextBox();Label status=new Label();Button install=new Button();Image panel;
        public SetupWindow(bool elevated) {
            Text="REPRINT Setup â€¢ 0.2.0";Icon=Icon.ExtractAssociatedIcon(InstallEngine.Exe);ClientSize=new Size(720,760);FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;
            BackColor=Color.FromArgb(25,28,26);ForeColor=Color.FromArgb(223,210,178);Font=new Font("Segoe UI",10);
            panel=InstallEngine.Panel();Controls.Add(new PictureBox{Image=panel,SizeMode=PictureBoxSizeMode.Zoom,Bounds=new Rectangle(20,18,680,385)});
            Controls.Add(new Label{Text="REPRINT  /  GENERATION TAPE EFFECT",Bounds=new Rectangle(26,406,660,28),Font=new Font("Segoe UI",16,FontStyle.Bold)});
            Controls.Add(new Label{Text="Select what to install. Includes the GPLv3 license and full source code.",Bounds=new Rectangle(28,443,665,32)});
            vst.Text="VST3 effect plugin";vst.Checked=true;vst.SetBounds(28,480,300,27);
            standalone.Text="Standalone development app";standalone.Checked=true;standalone.SetBounds(342,480,330,27);
            allUsers.Text="Install for all users (administrator)";allUsers.Checked=elevated;allUsers.SetBounds(28,515,430,27);
            desktop.Text="Desktop shortcut";desktop.Checked=true;desktop.SetBounds(480,515,213,27);
            standalone.CheckedChanged+=(s,e)=>desktop.Enabled=standalone.Checked;
            Controls.AddRange(new Control[]{vst,standalone,allUsers,desktop});
            Controls.Add(new Label{Text="Application folder",Bounds=new Rectangle(28,552,200,25)});folder.SetBounds(28,580,560,28);
            var browse=new Button{Text="Browseâ€¦",ForeColor=Color.Black,BackColor=Color.FromArgb(223,210,178),UseVisualStyleBackColor=false,FlatStyle=FlatStyle.Flat,Bounds=new Rectangle(599,579,94,30)};browse.Click+=(s,e)=>{using(var d=new FolderBrowserDialog()){d.SelectedPath=folder.Text;if(d.ShowDialog()==DialogResult.OK)folder.Text=d.SelectedPath;}};Controls.AddRange(new Control[]{folder,browse});
            status.SetBounds(28,618,660,52);Controls.Add(status);allUsers.CheckedChanged+=(s,e)=>UpdatePaths();UpdatePaths();
            install.Text="Install REPRINT";install.SetBounds(475,690,218,44);install.BackColor=Color.FromArgb(197,155,84);install.ForeColor=Color.Black;install.Click+=Install;Controls.Add(install);
            var license=new Button{Text="Read GPLv3 license",ForeColor=Color.Black,BackColor=Color.FromArgb(223,210,178),UseVisualStyleBackColor=false,FlatStyle=FlatStyle.Flat,Bounds=new Rectangle(28,690,205,44)};license.Click+=(s,e)=>{var files=InstallEngine.VerifyPayload();using(var dialog=new Form{Text="REPRINT â€¢ GPLv3",Width=740,Height=650}){dialog.Controls.Add(new TextBox{Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Vertical,Dock=DockStyle.Fill,Text=Encoding.UTF8.GetString(files["docs/LICENSE"])});dialog.ShowDialog(this);}};Controls.Add(license);
        }
        string VstRoot {get {return allUsers.Checked?Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonProgramFiles),"VST3"):Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","Common","VST3");}}
        void UpdatePaths(){folder.Text=allUsers.Checked?Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"REPRINT"):Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","REPRINT");status.Text="VST3 location: "+VstRoot+"\nClose your DAW before installing; rescan plugins afterward.";}
        void Install(object sender,EventArgs e) {
            if(!vst.Checked&&!standalone.Checked){MessageBox.Show("Select VST3 or the standalone app.",Text);return;}
            if(allUsers.Checked&&!InstallEngine.Admin()){try{
                string options="--all-users --continue-install"+(vst.Checked?"":" --no-vst")+(standalone.Checked?"":" --no-standalone")+(desktop.Checked?"":" --no-desktop")+" --app-root-base64 "+Convert.ToBase64String(Encoding.UTF8.GetBytes(folder.Text));
                Process.Start(new ProcessStartInfo(InstallEngine.Exe,options){UseShellExecute=true,Verb="runas"});Close();
            }catch(Exception ex){MessageBox.Show("Administrator approval was not completed. REPRINT has not been installed.\n\n"+ex.Message,Text);}return;}
            install.Enabled=false;UseWaitCursor=true;Application.DoEvents();
            try{InstallEngine.Install(folder.Text,VstRoot,vst.Checked,standalone.Checked,allUsers.Checked,false,desktop.Checked);MessageBox.Show("REPRINT is installed. Rescan your DAW's VST3 plugins.\n\nApplication folder: "+folder.Text+(vst.Checked?"\n\nVST3 bundle: "+Path.Combine(VstRoot,"REPRINT.vst3"):"\n\nVST3 was not selected."),Text);Close();}
            catch(Exception ex){MessageBox.Show("Installation failed: "+ex.Message,Text);install.Enabled=true;}finally{UseWaitCursor=false;}
        }
        protected override void Dispose(bool disposing){if(disposing&&panel!=null)panel.Dispose();base.Dispose(disposing);}
        public void ContinueInstall(string[] args) {
            if(!InstallEngine.Admin())throw new UnauthorizedAccessException("Administrator approval is required for all-users installation.");
            allUsers.Checked=true;
            vst.Checked=Array.IndexOf(args,"--no-vst")<0;
            standalone.Checked=Array.IndexOf(args,"--no-standalone")<0;
            desktop.Checked=Array.IndexOf(args,"--no-desktop")<0;
            int rootIndex=Array.IndexOf(args,"--app-root-base64");
            if(rootIndex>=0){if(rootIndex+1>=args.Length)throw new ArgumentException("Missing application folder.");folder.Text=Encoding.UTF8.GetString(Convert.FromBase64String(args[rootIndex+1]));}
            Shown+=(s,e)=>BeginInvoke(new Action(()=>Install(this,EventArgs.Empty)));
        }
    }
    static class Program {
        [STAThread] static int Main(string[] args) {
            try {
                Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
                if(args.Length>0&&args[0]=="--verify-payload"){InstallEngine.VerifyPayload();return 0;}
                if(args.Length>=2&&args[0]=="--test-install"){InstallEngine.Install(Path.Combine(args[1],"App"),Path.Combine(args[1],"VST3"),Array.IndexOf(args,"--no-vst")<0,Array.IndexOf(args,"--no-standalone")<0,false,true,Array.IndexOf(args,"--desktop-shortcut")>=0);return 0;}
                if(args.Length==2&&args[0]=="--test-uninstall"){InstallEngine.Uninstall(Path.Combine(args[1],"App"),true);return 0;}
                if(args.Length==2&&args[0]=="--preview"){using(var f=new SetupWindow(false)){f.Opacity=0;f.ShowInTaskbar=false;f.Show();Application.DoEvents();using(var b=new Bitmap(f.Width,f.Height)){f.DrawToBitmap(b,new Rectangle(0,0,f.Width,f.Height));b.Save(args[1],System.Drawing.Imaging.ImageFormat.Png);}f.Close();}return 0;}
                if(args.Length==2&&args[0]=="--uninstall") {
                    if(MessageBox.Show("Remove REPRINT? Modified files will be kept.","REPRINT",MessageBoxButtons.YesNo)!=DialogResult.Yes)return 0;
                    var marker=XDocument.Load(Path.Combine(args[1],"install-manifest.xml"));bool all=(bool)marker.Root.Attribute("allUsers");
                    if(all&&!InstallEngine.Admin()){Process.Start(new ProcessStartInfo(InstallEngine.Exe,"--uninstall \""+args[1]+"\""){UseShellExecute=true,Verb="runas"});return 0;}
                    string helper=Path.Combine(Path.GetTempPath(),"REPRINT-Uninstall-"+Guid.NewGuid().ToString("N")+".exe");File.Copy(InstallEngine.Exe,helper);
                    Process.Start(new ProcessStartInfo(helper,"--finish-uninstall \""+args[1]+"\" "+Process.GetCurrentProcess().Id){UseShellExecute=false});return 0;
                }
                if(args.Length==3&&args[0]=="--finish-uninstall") {
                    try{if(!Process.GetProcessById(int.Parse(args[2])).WaitForExit(30000))return 1;}catch(ArgumentException){}
                    InstallEngine.Uninstall(args[1],false);MessageBox.Show("REPRINT was removed.","REPRINT");return 0;
                }
                using(var window=new SetupWindow(args.Length>0&&args[0]=="--all-users")) {
                    if(Array.IndexOf(args,"--continue-install")>=0)window.ContinueInstall(args);
                    Application.Run(window);
                }return 0;
            }catch(Exception ex){Console.Error.WriteLine(ex.ToString());if(args.Length>0&&args[0].StartsWith("--test")||args.Length>0&&args[0]=="--verify-payload")return 1;MessageBox.Show(ex.Message,"REPRINT Setup");return 1;}
        }
    }
}
