using System;
using System.IO;
using System.Text;

namespace CGC_Sim_IOS
{
    // Takes everything written to the console, shows it, and adds it to a file a line at a time with the
    // time. Console.SetOut makes it safe to use from any thread.
    public class MessageLog : TextWriter
    {
        private const long MAX_SIZE = 5000000;  // bytes, checked when the station starts

        private readonly string file;
        private readonly StringBuilder line = new StringBuilder();
        private bool failing = false;

        // Where the messages are shown.
        public TextWriter Screen { get; set; }

        public MessageLog(TextWriter screen, string file)
        {
            Screen = screen;
            this.file = file;
            KeepSmall();
        }

        public override Encoding Encoding
        {
            get { return Encoding.UTF8; }
        }

        // All the other ways of writing end up here.
        public override void Write(char value)
        {
            Screen.Write(value);
            if (value == '\n')
            {
                Save(line.ToString());
                line.Clear();
            }
            else if (value != '\r')
            {
                line.Append(value);
            }
        }

        // Not being able to save a message mustn't affect the station, so just say so, once.
        private void Save(string message)
        {
            try
            {
                File.AppendAllText(file, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss ") + message + Environment.NewLine);
                failing = false;
            }
            catch (Exception ex)
            {
                if (!failing)
                {
                    failing = true;
                    Screen.WriteLine("Unable to save the messages: " + ex.Message);
                }
            }
        }

        // Starts a new file if it's getting big, and keeps the last one.
        private void KeepSmall()
        {
            try
            {
                if (File.Exists(file) && new FileInfo(file).Length > MAX_SIZE)
                {
                    string old = Path.ChangeExtension(file, ".old.log");
                    File.Delete(old);
                    File.Move(file, old);
                }
            }
            catch (Exception)
            {
                // Carry on with the big one. If that can't be used either then Save will say so.
            }
        }
    }
}
