// Windows x64 public playtest. WindowsRelease.py binds the version, options and verified archive.
using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

[assembly: AssemblyTitle("Silicon Envy: GPU Tycoon")]
[assembly: AssemblyProduct("Silicon Envy")]
[assembly: AssemblyVersion("@@VERSION@@")]
[assembly: AssemblyInformationalVersion("@@VERSION@@")]

internal sealed class Playtest : Form
{
    const string Build = "@@VERSION@@";
    const string Payload = "@@SHA256@@";
    const string Offline = @"@@OPTIONS@@";
    const string Repo = "scottiespitfire/silicon-envy";
    const string Releases = "https://github.com/" + Repo + "/releases";
    const string Exe = @"Vectra\Binaries\Win64\Vectra.exe";
    const string Pak = @"Vectra\Content\Paks\Vectra-Windows.pak";
    static readonly string Root = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "SiliconEnvy");
    static readonly Color Lime = Color.FromArgb(192, 246, 91);
    static readonly Color Paper = Color.FromArgb(251, 249, 240);
    static readonly Color Slate = Color.FromArgb(16, 23, 25);
    readonly Label status = new Label();
    readonly Label install = new Label();
    readonly Button play = new Button();
    readonly Button updates = new Button();
    string directory;
    string tag;

    // Only numeric releases with our Windows asset qualify. Never run downloaded code.
    public class Asset
    {
        public string name { get; set; }
        public string state { get; set; }
        public long size { get; set; }
    }
    public class Release
    {
        public string tag_name { get; set; }
        public bool draft { get; set; }
        public bool prerelease { get; set; }
        public Asset[] assets { get; set; }
    }
    static string NewVersion(string json, string local)
    {
        var list = new JavaScriptSerializer { MaxJsonLength = 1048576 }.Deserialize<Release[]>(json);
        var newest = new Version(local);
        string found = null;
        foreach (var item in list)
        {
            if (item == null || item.draft || item.prerelease || item.assets == null ||
                !Regex.IsMatch(item.tag_name ?? "", @"\Av[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}\z")) continue;
            Version v;
            if (!Version.TryParse(item.tag_name.Substring(1), out v) || v <= newest) continue;
            if (!Array.Exists(item.assets, a => a != null && a.name == "SiliconEnvy.exe" &&
                                a.state == "uploaded" && a.size > 0)) continue;
            newest = v;
            found = item.tag_name;
        }
        return found;
    }

    static string Check()
    {
        ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
        var req = (HttpWebRequest)WebRequest.Create("https://api.github.com/repos/" + Repo + "/releases?per_page=30");
        req.UserAgent = "SiliconEnvy-Playtest";
        req.Accept = "application/vnd.github+json";
        req.AllowAutoRedirect = false;
        req.Timeout = req.ReadWriteTimeout = 4500;
        using (var response = (HttpWebResponse)req.GetResponse())
        using (var stream = response.GetResponseStream())
        using (var reader = new StreamReader(stream))
        {
            if (response.StatusCode != HttpStatusCode.OK) throw new IOException();
            var buffer = new char[1048577];
            int count = reader.ReadBlock(buffer, 0, buffer.Length);
            if (count == buffer.Length) throw new InvalidDataException();
            return NewVersion(new string(buffer, 0, count), Build);
        }
    }

    static string Hash(Stream input)
    {
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(input)).Replace("-", "").ToLowerInvariant();
    }

    static string Member(string root, string name)
    {
        if (String.IsNullOrWhiteSpace(name) || name.IndexOfAny(new[] { ':', '\\' }) >= 0 ||
            Path.IsPathRooted(name)) throw new InvalidDataException();
        foreach (string part in name.Split('/'))
            if (part.Length == 0 || part.TrimEnd('.', ' ') != part) throw new InvalidDataException();
        string full = Path.GetFullPath(Path.Combine(root, name));
        if (!full.StartsWith(root + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException();
        return full;
    }

    static string Unpack(string home, IProgress<int> progress)
    {
        // Separate build directories leave previous versions and the shared profile untouched.
        string builds = Path.Combine(home, "Builds");
        Directory.CreateDirectory(builds);
        string dest = Path.Combine(builds, Build + "-" + Payload.Substring(0, 12));
        string marker = Path.Combine(dest, "Complete.sha256");
        using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("Game.zip"))
        {
            bool ready = File.Exists(marker) && File.ReadAllText(marker) == Payload;
            if (Hash(stream) != Payload) throw new InvalidDataException("Download incomplete. Please download the EXE again.");
            stream.Position = 0;
            using (var zip = new ZipArchive(stream, ZipArchiveMode.Read))
            {
                if (zip.GetEntry(Exe.Replace('\\', '/')) == null || zip.GetEntry(Pak.Replace('\\', '/')) == null)
                    throw new InvalidDataException("Incomplete game package.");
                long total = 0;
                foreach (var entry in zip.Entries)
                {
                    var info = new FileInfo(Member(dest, entry.FullName));
                    total += entry.Length;
                    if (!info.Exists || info.Length != entry.Length ||
                        (info.Attributes & FileAttributes.ReparsePoint) != 0) ready = false;
                }
                if (ready) return dest;
                if (new DriveInfo(Path.GetPathRoot(builds)).AvailableFreeSpace < total + 67108864L)
                    throw new IOException("Free at least " + (total / 1048576 + 65) + " MB on the game drive.");

                var temp = Path.Combine(builds, "Installing-" + Guid.NewGuid().ToString("N"));
                Directory.CreateDirectory(temp);
                try
                {
                    long written = 0;
                    int last = -1;
                    var buffer = new byte[262144];
                    foreach (var entry in zip.Entries)
                    {
                        var output = Member(temp, entry.FullName);
                        Directory.CreateDirectory(Path.GetDirectoryName(output));
                        using (var src = entry.Open())
                        using (var file = new FileStream(output, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                        {
                            int n;
                            while ((n = src.Read(buffer, 0, buffer.Length)) > 0)
                            {
                                file.Write(buffer, 0, n);
                                written += n;
                                int pct = (int)(written * 100 / total);
                                if (progress != null && pct != last) progress.Report(last = pct);
                            }
                            if (file.Length != entry.Length) throw new InvalidDataException(entry.FullName);
                        }
                    }
                    File.WriteAllText(Path.Combine(temp, "Complete.sha256"), Payload);
                    if (Directory.Exists(dest))
                        Directory.Move(dest, dest + "-old-" + Guid.NewGuid().ToString("N"));
                    Directory.Move(temp, dest);
                    return dest;
                }
                finally { if (Directory.Exists(temp)) Directory.Delete(temp, true); }
            }
        }
    }

    static Process Start(string dir, string profile, bool test)
    {
        Directory.CreateDirectory(profile);
        var path = Path.Combine(dir, Exe);
        var args = Offline + " -UserDir=\"" + profile + "\"";
        if (test) args += " -VectraSmoke -nullrhi -nosound -nosplash -unattended -NoP4 -NoTrace -NoCrashDialog -NoZenAutoLaunch -Multiprocess -abslog=\"" +
            Path.Combine(profile, "Test.log") + "\"";
        return Process.Start(new ProcessStartInfo(path, args)
            { WorkingDirectory = Path.GetDirectoryName(path), UseShellExecute = false });
    }

    void AddLine(Label label, string text, int y, Color color)
    {
        label.SetBounds(30, y, 504, 26);
        label.Text = text;
        label.ForeColor = color;
        Controls.Add(label);
    }

    void AddButton(Button button, string caption, int x, int width, Color background, Color foreground)
    {
        button.SetBounds(x, 239, width, 44);
        button.Text = caption;
        button.FlatStyle = FlatStyle.Flat;
        button.FlatAppearance.BorderSize = 0;
        button.BackColor = background;
        button.ForeColor = foreground;
        button.Font = new Font("Segoe UI", 11F, FontStyle.Bold);
        Controls.Add(button);
    }

    Playtest()
    {
        Text = "Silicon Envy  " + Build;
        Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        AutoScaleDimensions = new SizeF(96F, 96F);
        AutoScaleMode = AutoScaleMode.Dpi;
        Font = new Font("Segoe UI", 10.5F);
        BackColor = Slate;
        ClientSize = new Size(564, 314);
        var logo = new PictureBox { SizeMode = PictureBoxSizeMode.Zoom };
        logo.SetBounds(30, 24, 415, 82);
        using (var resource = Assembly.GetExecutingAssembly().GetManifestResourceStream("Logo.png"))
        using (var source = Image.FromStream(resource)) logo.Image = new Bitmap(source);
        Controls.Add(logo);
        var version = new Label();
        AddLine(version, "WINDOWS    /    SOLO PLAYTEST    /    " + Build, 124, Lime);
        version.Font = new Font("Consolas", 11F, FontStyle.Bold);
        AddLine(install, "Checking game files…", 162, Paper);
        AddLine(status, "Checking GitHub for updates…", 190, Color.FromArgb(188, 203, 203));
        AddButton(play, "Play", 30, 242, Lime, Slate);
        AddButton(updates, "View releases", 282, 252, Color.FromArgb(42, 55, 58), Paper);
        play.Enabled = false;
        AcceptButton = play;
        updates.Click += delegate {
            try { Process.Start(new ProcessStartInfo(Releases + (tag == null ? "" : "/tag/" + tag)) { UseShellExecute = true }); }
            catch { MessageBox.Show(this, Releases, "Open this page in your browser"); }
        };
        play.Click += delegate {
            try { using (Start(directory, Path.Combine(Root, "Player"), false)) { } Close(); }
            catch (Exception e) { MessageBox.Show(this, e.Message, "Could not start Silicon Envy"); }
        };
        Shown += delegate { GetUpdates(); Prepare(); };
    }

    async void GetUpdates()
    {
        try
        {
            tag = await Task.Run(() => Check());
            if (IsDisposed) return;
            if (tag == null) status.Text = "No newer Windows playtest found.";
            else
            {
                status.ForeColor = Lime;
                status.Text = "New version available. You can still play " + Build + ".";
                updates.Text = "Get " + tag + " on GitHub";
            }
        }
        catch (Exception)
        {
            if (!IsDisposed) status.Text = "Update check unavailable. You can still play offline.";
        }
    }

    async void Prepare()
    {
        var progress = new Progress<int>(n => { if (!IsDisposed) install.Text = "Preparing game files    " + n + "%"; });
        try
        {
            directory = await Task.Run(() => Unpack(Root, progress));
            if (IsDisposed) return;
            install.Text = "Ready to play. Saves stay on this PC.";
            play.Enabled = true;
            play.Focus();
        }
        catch (Exception e)
        {
            if (!IsDisposed) { install.Text = "Could not prepare the game."; MessageBox.Show(this, e.Message, Text); }
        }
    }

    static int Test()
    {
        const string asset = @", ""assets"":[{""name"":""SiliconEnvy.exe"",""state"":""uploaded"",""size"":123}]}";
        string feed = "[{\"tag_name\":\"v0.21.9\"" + asset + ",{\"tag_name\":\"v0.21.10\"" + asset +
            ",{\"tag_name\":\"v0.21.11\",\"prerelease\":true" + asset +
            ",{\"tag_name\":\"v0.21.12\",\"draft\":true" + asset +
            ",{\"tag_name\":\"v0.21.13\",\"assets\":[]},{\"tag_name\":\"v0.21.14/other\"" + asset + "]";
        if (NewVersion(feed, "0.21.9") != "v0.21.10" || NewVersion(feed, "0.21.10") != null ||
            NewVersion(feed.Replace("uploaded", "new"), "0.21.9") != null ||
            NewVersion(feed.Replace(".exe", ".zip"), "0.21.9") != null) return 2;
        string home = Path.Combine(Path.GetTempPath(), "SE Test " + Guid.NewGuid().ToString("N"));
        foreach (var path in new[] { "../escape", "/root", "C:/bad", "folder\\bad", "folder/.. /bad" })
        {
            try { Member(home, path); return 3; } catch (InvalidDataException) { }
        }
        var dir = Unpack(home, null);
        string profile = Path.Combine(home, "Player");
        Directory.CreateDirectory(profile);
        File.WriteAllText(Path.Combine(profile, "keep"), "saved");
        if (Unpack(home, null) != dir || File.ReadAllText(Path.Combine(profile, "keep")) != "saved") return 4;
        using (var process = Start(dir, profile, true))
        {
            if (!process.WaitForExit(180000) || process.ExitCode != 0) return 5;
        }
        var log = File.ReadAllText(Path.Combine(profile, "Test.log"));
        if (!log.Contains("VECTRA_SMOKE_PASS") || log.Contains("Fatal error:") ||
            log.Contains("Ensure condition failed") || log.Contains("LogTemp: Error:")) return 6;
        return 0;
    }

    [STAThread]
    static int Main(string[] args)
    {
        if (args.Length == 1 && args[0] == "--self-test")
        {
            try { return Test(); }
            catch (Exception e) { File.WriteAllText(Path.Combine(Path.GetTempPath(), "SE-Test-Error.log"), e.ToString()); return 7; }
        }
        bool first;
        using (var gate = new System.Threading.Mutex(true, "Local\\SiliconEnvy-" + Build, out first))
        {
            if (!first) return 1;
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new Playtest());
            return 0;
        }
    }
}
