using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Security.Cryptography;
using System.Text;
using System.Windows.Forms;
using System.Web.Script.Serialization;

sealed class Workshop : Form {
    const string Build="0.21.32";
    const string Prefix="SE2132";
    const string Port="42783";
    static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
    static readonly string Game=Path.Combine(Root,@"Vectra\Binaries\Win64\Vectra.exe");
    static readonly string Data=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"SiliconEnvyPrivate");
    static readonly Color Lime=Color.FromArgb(192,246,91), Ink=Color.FromArgb(16,23,25);
    static readonly string Offline=@"@@OFFLINE@@";
    readonly Label info=new Label(), own=new Label();
    readonly TextBox code=new TextBox();
    readonly ComboBox peers=new ComboBox(), founder=new ComboBox();
    Process game;
    class Node {public string[] TailscaleIPs {get;set;} public bool Online {get;set;} public string HostName {get;set;} }
    class Status {public string BackendState {get;set;} public Node Self {get;set;} public Dictionary<string,Node> Peer {get;set;} }
    class Peer {
        public string Id,Name;
        public override string ToString(){return Name+"   "+Id;}
    }
    static uint Address(string ip) {
        IPAddress a;
        if(!IPAddress.TryParse(ip,out a)||a.ToString()!=ip) return 0;
        byte[] b=a.GetAddressBytes();
        if(b.Length!=4||b[0]!=100||b[1]<64||b[1]>127) return 0;
        return (uint)(100<<24|b[1]<<16|b[2]<<8|b[3]);
    }
    static string V4(Node n) {return n==null||n.TailscaleIPs==null?null:n.TailscaleIPs.FirstOrDefault(x=>Address(x)!=0);}
    static List<Peer> Devices(Status data,string self) {
        if(data==null||data.BackendState!="Running"||String.IsNullOrEmpty(self))
            throw new Exception("Sign in to Tailscale and connect this PC first.");
        var list=new List<Peer>();
        if(data.Peer!=null) foreach(var n in data.Peer.Values){
            string ip=V4(n);
            if(ip!=null && ip!=self && n.Online) list.Add(new Peer{Id=ip,Name=n.HostName});
        }
        return list;
    }
    static string ServiceMessage(string detail) {
        return detail.IndexOf("access is denied",StringComparison.OrdinalIgnoreCase)>=0 ?
            "Windows blocked access to Tailscale. Start the launcher from your normal signed-in Windows desktop." :
            "Open Tailscale, sign in and click Refresh PCs.";
    }
    static List<Peer> Network(out string self) {
        string cli=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),@"Tailscale\tailscale.exe");
        if(!File.Exists(cli)) throw new Exception("Install Tailscale on both PCs first. Solo works offline.");
        var ps=new ProcessStartInfo(cli,"status --json"){UseShellExecute=false,CreateNoWindow=true,
            RedirectStandardOutput=true,RedirectStandardError=true,StandardOutputEncoding=Encoding.UTF8};
        using(var p=Process.Start(ps)){
            var output=p.StandardOutput.ReadToEndAsync();
            var error=p.StandardError.ReadToEndAsync();
            if(!p.WaitForExit(5500)){p.Kill();throw new Exception("Tailscale did not respond. Reconnect and retry.");}
            if(p.ExitCode!=0) throw new Exception(ServiceMessage(error.Result));
            Status data=new JavaScriptSerializer().Deserialize<Status>(output.Result);
            self=V4(data==null?null:data.Self);
            var list=Devices(data,self);
            bool here=NetworkInterface.GetAllNetworkInterfaces().Any(n=>n.OperationalStatus==OperationalStatus.Up &&
                (n.Description.IndexOf("Tailscale",StringComparison.OrdinalIgnoreCase)>=0||
                 n.Name.IndexOf("Tailscale",StringComparison.OrdinalIgnoreCase)>=0) &&
                 n.GetIPProperties().UnicastAddresses.Any(addr=>addr.Address.ToString()==V4(data.Self)));
            if(!here) throw new Exception("No active Tailscale adapter matches this address.");
            return list;
        }
    }
    static string Generate(){
        var bytes=new byte[32];
        using(var rng=RandomNumberGenerator.Create()) rng.GetBytes(bytes);
        return Prefix+"-"+Convert.ToBase64String(bytes).TrimEnd('=').Replace('+','-').Replace('/','_');
    }
    static string Key(string invite){
        if(!invite.StartsWith(Prefix+"-",StringComparison.Ordinal)||invite.Length!=Prefix.Length+44)
            throw new Exception("Paste the full private code from a host using version "+Build+".");
        byte[] bytes=Convert.FromBase64String(invite.Substring(Prefix.Length+1).Replace('-','+').Replace('_','/')+"=");
        if(bytes.Length!=32) throw new Exception("Incomplete code.");
        return BitConverter.ToString(bytes).Replace("-","").ToLowerInvariant();
    }
    static ProcessStartInfo Prepare(string mode,string self,string peer,string ticket) {
        var start=new ProcessStartInfo(Game,Offline+" -Multiprocess -UserDir=\""+Data+"\""){
            WorkingDirectory=Path.GetDirectoryName(Game),UseShellExecute=false};
        foreach(string key in new[]{"ENVY_PRIVATE_VISIT","ENVY_VISIT_BIND","ENVY_VISIT_PEER"}) start.EnvironmentVariables.Remove(key);
        if(mode=="Solo") return start;
        if((mode!="Host" && mode!="Guest") || Address(self)==0 || (mode=="Guest" && Address(peer)==0) || (peer!="" && self==peer))
            throw new Exception("Select a different connected PC.");
        start.Arguments+=" -VisitPrivate -Visit"+mode+" -VisitPort="+Port;
        start.EnvironmentVariables["ENVY_PRIVATE_VISIT"]=Key(ticket);
        start.EnvironmentVariables["ENVY_VISIT_BIND"]=Address(self).ToString();
        if(!String.IsNullOrEmpty(peer)) start.EnvironmentVariables["ENVY_VISIT_PEER"]=Address(peer).ToString();
        return start;
    }
    void RunGame(string mode){
        if(game!=null && !game.HasExited) throw new Exception("Close the current game before starting another session.");
        if(!File.Exists(Game)) throw new Exception("Extract the entire ZIP before opening the launcher.");
        string self="",peer="",ticket="";
        if(mode!="Solo"){
            var active=Network(out self);
            var selected=peers.SelectedItem as Peer;
            if(mode=="Guest" && selected==null) throw new Exception("Refresh PCs, then select the host computer.");
            if(selected!=null){
                if(!active.Any(n=>n.Id==selected.Id && n.Name==selected.Name)) throw new Exception("That PC is no longer online. Refresh PCs.");
                peer=selected.Id;
            }
            ticket=mode=="Host"?Generate():code.Text.Trim();
        }
        var launch=Prepare(mode,self,peer,ticket);
        if(mode!="Solo" && founder.SelectedIndex>0) launch.Arguments+=" -FounderLook="+(founder.SelectedIndex-1);
        Directory.CreateDirectory(Data);
        game=Process.Start(launch);
        code.Text=mode=="Host"?ticket:"";
        if(mode=="Host"){
            bool copied=false;
            try{Clipboard.SetText(ticket);copied=true;}catch(Exception){}
            info.Text=copied?"Code auto-copied to clipboard! Send privately. Open a company to start the 3-minute invite.":
                "Send the code privately. Open a company, then ask your friend to join within 3 minutes.";
        }else{
            info.Text=mode=="Guest"?"Check the company name in the game and press Enter to join.":"Your solo saves are on this PC.";
        }
    }
    T Add<T>(T c,string title,int x,int y,int w,int h) where T:Control{
        c.SetBounds(x,y,w,h); c.Text=title;c.ForeColor=ForeColor;c.BackColor=Color.FromArgb(30,41,44);
        if(c is Label)c.BackColor=Ink;
        Controls.Add(c);return c;
    }
    void ButtonAt(string title,int x,int y,int w,Action act){
        var b=Add(new Button(),title,x,y,w,38);
        b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;b.ForeColor=Lime;
        b.Click+=(o,e)=>{try{act();}catch(Exception ex){info.Text=ex.Message;}};
    }
    Workshop(){
        Text="Silicon Envy   /   Private test "+Build;
        AutoScaleMode=AutoScaleMode.Dpi;AutoScaleDimensions=new SizeF(96,96);
        ClientSize=new Size(666,410);StartPosition=FormStartPosition.CenterScreen;
        Font=new Font("Segoe UI",10);ForeColor=Color.FromArgb(251,249,240);BackColor=Ink;
        FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        Add(new Label(),"SILICON ENVY   /   "+Build,26,24,412,39).Font=new Font("Segoe UI",17,FontStyle.Bold);
        ButtonAt("Play solo",488,21,148,()=>RunGame("Solo"));
        Add(own,"PRIVATE CO-OP    /    Connect both PCs to Tailscale first.",28,84,606,26).ForeColor=Lime;
        peers.DropDownStyle=ComboBoxStyle.DropDownList;
        Add(peers,"",28,119,438,33);
        ButtonAt("Refresh PCs",488,113,148,()=>{
            string self;peers.Items.Clear();
            foreach(var p in Network(out self))peers.Items.Add(p);
            own.Text="THIS PC    /    "+self;
            info.Text=peers.Items.Count==0?"No other PCs online. Check sharing and reconnect.":"Choose the other PC. Host creates a code. Guests paste it below.";
        });
        Add(new Label(),"One-use invitation code",28,169,540,24);
        Add(code,"",28,199,607,31);code.Font=new Font("Consolas",11);code.MaxLength=120;
        ButtonAt("Host",28,245,175,()=>RunGame("Host"));
        ButtonAt("Copy code",220,245,184,()=>{Key(code.Text.Trim());Clipboard.SetText(code.Text.Trim());info.Text="Copied. Send privately to the selected friend.";});
        ButtonAt("Join",421,245,214,()=>RunGame("Guest"));
        Add(new Label(),"Your co-op character",28,302,196,30);
        founder.DropDownStyle=ComboBoxStyle.DropDownList;
        founder.Items.AddRange(new object[]{"Automatic by seat","Ren  /  Amber bomber","Nia  /  Teal coveralls","Eli  /  Rust jacket","Isa  /  Blue hoodie"});
        founder.SelectedIndex=0;
        Add(founder,"",230,300,405,32);
        Add(info,"Select Refresh PCs to begin a private session.",28,345,605,55);
    }
    static int Check(){
        string a="100.64.0.1",b="100.127.254.2",invite=Generate();
        if(Address(a)!=0x64400001u || Address(b)!=0x647ffe02u || Address("100.128.0.1")!=0 || Address("127.0.0.1")!=0) return 1;
        var host=Prepare("Host",a,b,invite);var guest=Prepare("Guest",b,a,invite);
        if(host.Arguments.Contains(invite)||host.Arguments.Contains(Key(invite))||
           host.EnvironmentVariables["ENVY_PRIVATE_VISIT"]!=guest.EnvironmentVariables["ENVY_PRIVATE_VISIT"]||
           host.EnvironmentVariables["ENVY_VISIT_BIND"]!=guest.EnvironmentVariables["ENVY_VISIT_PEER"]||
           Prepare("Solo","","","").EnvironmentVariables.ContainsKey("ENVY_PRIVATE_VISIT"))return 2;
        try{Prepare("Guest",a,a,invite);return 3;}catch(Exception){}
        try{Prepare("Guest",a,b,"old");return 4;}catch(Exception){}
        var oneWay=Prepare("Host",a,"",invite);
        if(oneWay.EnvironmentVariables.ContainsKey("ENVY_VISIT_PEER") || oneWay.EnvironmentVariables["ENVY_VISIT_BIND"]!=Address(a).ToString())return 11;
        var s=new JavaScriptSerializer().Deserialize<Status>(@"{""BackendState"":""Running"",""Self"":{""TailscaleIPs"":[""100.64.0.1""]},""Peer"":{""v"":{""Online"":true,""TailscaleIPs"":[""100.127.254.2""]},""off"":{""Online"":false,""TailscaleIPs"":[""100.64.0.3""]}}}");
        if(Devices(s,V4(s.Self)).Single().Id!=b)return 5;
        if(!ServiceMessage("Access is denied.").StartsWith("Windows blocked"))return 7;
        s.BackendState="Stopped";
        try{Devices(s,a);return 8;}catch(Exception){}
        s.BackendState="Running";
        s.Peer["v"].TailscaleIPs=new[]{a,"192.168.0.1"};
        if(Devices(s,a).Count!=0)return 9;
        try{Key("SE2129-"+invite.Substring(Prefix.Length+1));return 10;}catch(Exception){}
        using(var form=new Workshop()){if(form.Controls.Count<12 || form.founder.Items.Count!=5 || form.founder.SelectedIndex!=0)return 6;}
        return 0;
    }
    [STAThread] static int Main(string[] args){
        Application.EnableVisualStyles();
        if(args.Length==1 && args[0]=="--check") return Check();
        Application.Run(new Workshop());return 0;
    }
}