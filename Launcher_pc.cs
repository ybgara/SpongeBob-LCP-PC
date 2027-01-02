using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Threading;
using System.Windows.Forms;

class Launcher : Form
{
    const string GameExe = "SpongeBobLCP.exe";
    readonly string root = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, @"out\build\release");
    readonly Label status = new Label();
    readonly Button play, setup;
    Image cover;
    bool copying;

    Launcher()
    {
        Text = "Lights, Camera, Pants! - PC";
        ClientSize = new Size(820, 480);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        DoubleBuffered = true;

        string art = Path.Combine(root, "sampul.png");
        if (File.Exists(art)) cover = Image.FromFile(art);

        play = Add("PLAY", 60, Play);
        setup = Add("SETUP (pilih ISO)", 125, Setup);
        Add("Folder save", 190, delegate { OpenFolder("hdd"); });
        Add("Folder texture", 255, delegate { OpenFolder(@"textures\replacement"); });
        Add("Exit", 320, delegate { Close(); });

        status.SetBounds(40, 420, 740, 40);
        status.BackColor = Color.Transparent;
        status.ForeColor = Color.FromArgb(60, 35, 10);
        status.Font = new Font("Segoe UI", 11);
        Controls.Add(status);
        RefreshState();

        FormClosing += delegate(object s, FormClosingEventArgs e)
        {
            if (copying) { e.Cancel = true; status.Text = "ISO masih disalin, tunggu sampai selesai."; }
        };
    }

    Button Add(string text, int y, EventHandler click)
    {
        var b = new Button();
        b.Text = text;
        b.SetBounds(520, y, 250, 52);
        b.FlatStyle = FlatStyle.Flat;
        b.FlatAppearance.BorderColor = Color.FromArgb(120, 70, 20);
        b.FlatAppearance.BorderSize = 3;
        b.BackColor = Color.FromArgb(255, 210, 63);
        b.ForeColor = Color.FromArgb(60, 35, 10);
        b.Font = new Font("Segoe UI", 14, FontStyle.Bold);
        b.Cursor = Cursors.Hand;
        b.Click += click;
        Controls.Add(b);
        return b;
    }

    bool HasGameFiles()
    {
        string a = Path.Combine(root, "assets");
        return Directory.Exists(a) &&
            (File.Exists(Path.Combine(a, "default.xbe")) || Directory.GetFiles(a, "*.iso").Length > 0);
    }

    void RefreshState()
    {
        bool ready = true;
        play.Enabled = ready;
        setup.Enabled = !ready;
        status.Text = ready
            ? "Siap dimainkan. Start pertama butuh waktu lebih lama."
            : "Klik SETUP, lalu pilih file ISO game milikmu.";
    }

    void Setup(object sender, EventArgs e)
    {
        var dlg = new OpenFileDialog();
        dlg.Filter = "File ISO (*.iso)|*.iso";
        if (dlg.ShowDialog(this) != DialogResult.OK) return;

        string source = dlg.FileName;
        string folder = Path.Combine(root, "assets");
        string target = Path.Combine(folder, Path.GetFileName(source));
        string part = target + ".part";
        copying = true;
        setup.Enabled = false;
        status.Text = "Menyalin ISO, mohon tunggu...";

        new Thread(delegate()
        {
            string error = null;
            try
            {
                Directory.CreateDirectory(folder);
                File.Copy(source, part, true);
                File.Move(part, target);
            }
            catch (Exception ex) { error = ex.Message; }
            BeginInvoke((MethodInvoker)delegate
            {
                copying = false;
                RefreshState();
                if (error != null) status.Text = "Gagal menyalin: " + error;
            });
        }).Start();
    }

    void Play(object sender, EventArgs e)
    {
        string exe = Path.Combine(root, GameExe);
        if (!File.Exists(exe)) { status.Text = GameExe + " tidak ada. Ekstrak ulang ZIP-nya."; return; }
        var info = new ProcessStartInfo(exe);
        info.WorkingDirectory = root;
        Process.Start(info);
        WindowState = FormWindowState.Minimized;
    }

    void OpenFolder(string name)
    {
        string path = Path.Combine(root, name);
        Directory.CreateDirectory(path);
        Process.Start("explorer.exe", "\"" + path + "\"");
    }

    protected override void OnPaintBackground(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        g.SmoothingMode = SmoothingMode.AntiAlias;
        using (var sea = new LinearGradientBrush(ClientRectangle,
            Color.FromArgb(40, 170, 210), Color.FromArgb(8, 45, 95), 90f))
            g.FillRectangle(sea, ClientRectangle);

        using (var bubble = new Pen(Color.FromArgb(90, 255, 255, 255), 2))
            for (int i = 0; i < 24; i++)
            {
                int size = 8 + (i * 13) % 30;
                g.DrawEllipse(bubble, (i * 137) % 800, (i * 89) % 400, size, size);
            }

        using (var sand = new SolidBrush(Color.FromArgb(214, 180, 110)))
            g.FillEllipse(sand, -100, 405, 1020, 200);

        if (cover != null)
        {
            float scale = Math.Min(440f / cover.Width, 350f / cover.Height);
            float w = cover.Width * scale, h = cover.Height * scale;
            g.DrawImage(cover, 40 + (440 - w) / 2, 40 + (350 - h) / 2, w, h);
        }
        else
        {
            using (var title = new Font("Segoe UI", 34, FontStyle.Bold))
                g.DrawString("Lights,\nCamera,\nPants!", title, Brushes.White, 60, 90);
        }
    }

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.Run(new Launcher());
    }
}
