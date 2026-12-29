using System.Configuration;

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

        // The scenario that P3D starts with: a file name as P3D's -fxml option takes it, or an empty string.
        public static string DefaultScenario
        {
            get { return Get("DefaultScenario", ""); }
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
