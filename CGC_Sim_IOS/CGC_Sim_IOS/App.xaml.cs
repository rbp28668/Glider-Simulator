using System;
using System.Collections.Generic;
using System.Configuration;
using System.Data;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Threading;

namespace CGC_Sim_IOS
{
    /// <summary>
    /// Interaction logic for App.xaml
    /// </summary>
    public partial class App : Application
    {
        private static readonly TimeSpan REPEAT_TIME = TimeSpan.FromMinutes(1);
        private static readonly object reportLock = new object();
        private static string errorFile = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "CGC_Sim_IOS errors.log");
        private static object lastReported;
        private static string lastError = "";
        private static DateTime lastErrorTime = DateTime.MinValue;

        // Everything written to the console. The window shows it once there is one.
        public static readonly MessageLog Messages = new MessageLog(Console.Out, Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "CGC_Sim_IOS messages.log"));

        public App()
        {
            Console.SetOut(Messages);
            Console.WriteLine("Station started");
            DispatcherUnhandledException += App_DispatcherUnhandledException;
            AppDomain.CurrentDomain.UnhandledException += CurrentDomain_UnhandledException;
        }

        // Something went wrong in a button, tab or timer. The rest of the station still works, so carry on.
        // Without a window (it's still starting, or has closed) there's nothing to carry on with, and the
        // program would be left running out of sight.
        private void App_DispatcherUnhandledException(object sender, DispatcherUnhandledExceptionEventArgs e)
        {
            bool carryOn = MainWindow != null && MainWindow.IsVisible;
            ReportError(carryOn ? "Unexpected error" : "Unexpected error, so the station has to close", e.Exception);
            e.Handled = carryOn;
        }

        // Windows is about to end the program, and it can't be stopped from here. Errors that
        // App_DispatcherUnhandledException didn't handle come here too, but are only recorded once.
        private static void CurrentDomain_UnhandledException(object sender, UnhandledExceptionEventArgs e)
        {
            ReportError("Unexpected error, so the station has to close", e.ExceptionObject);
        }

        // Shows an error in the station's messages, and adds the details to the file. Can be used from any
        // thread. One that keeps happening, such as from a timer, is only reported once a minute.
        public static void ReportError(string what, object error)
        {
            string details = Convert.ToString(error);
            lock (reportLock)
            {
                DateTime now = DateTime.UtcNow;
                if (ReferenceEquals(error, lastReported)) return;   // it's now closing the station
                lastReported = error;
                if (details == lastError && now - lastErrorTime < REPEAT_TIME) return;
                lastError = details;
                lastErrorTime = now;

                string where;
                try
                {
                    File.AppendAllText(errorFile, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss ") + what + Environment.NewLine
                        + details + Environment.NewLine + Environment.NewLine);
                    where = "Details are in " + errorFile;
                }
                catch (Exception ex)
                {
                    where = "Unable to save the details: " + ex.Message;
                }

                Exception exception = error as Exception;
                Console.WriteLine(what + ": " + (exception != null ? exception.Message : details) + " " + where);
            }
        }
    }
}
