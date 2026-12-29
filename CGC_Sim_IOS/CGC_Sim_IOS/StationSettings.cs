using System;
using System.Configuration;
using System.IO;

namespace CGC_Sim_IOS
{
    // Settings that depend on the machine, from the appSettings section of App.config
    // (CGC_Sim_IOS.exe.config once built).
    static class StationSettings
    {
        // The P3D program to start.
        public static string P3DProgram
        {
            get { return Get("P3DProgram", @"C:\SimP3Dv5\Lockheed Martin\Prepar3D v5\Prepar3D.exe"); }
        }

        // P3D's documents folder, which holds the scenarios. A full path, or relative to Documents.
        public static string P3DDocuments
        {
            get
            {
                string documents = Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
                return Path.Combine(documents, Get("P3DDocuments", "Prepar3D v5 Files"));
            }
        }

        public static string ScriptFolder
        {
            get { return Path.Combine(P3DDocuments, "Script"); }
        }

        // Address of P3DControl's web API. Always ends with a slash.
        public static string P3DControlUrl
        {
            get { return Get("P3DControlUrl", "http://localhost/p3dapi/").TrimEnd('/') + "/"; }
        }

        private static string Get(string name, string defaultValue)
        {
            string value = ConfigurationManager.AppSettings[name];
            return string.IsNullOrWhiteSpace(value) ? defaultValue : value.Trim();
        }
    }
}
