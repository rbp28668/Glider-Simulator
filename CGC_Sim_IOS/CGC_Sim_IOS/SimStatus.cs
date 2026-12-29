using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{
    // State of P3D and the glider, from P3DControl's sim/status command.
    class SimStatus
    {
        public bool Running { get; private set; }       // False while loading a scenario, or in P3D's menus
        public bool Paused { get; private set; }
        public bool Crashed { get; private set; }
        public bool Slewing { get; private set; }
        public int Resets { get; private set; }         // Goes up each time the scenario or a crash is reset

        public int Engines { get; private set; }
        public bool OnGround { get; private set; }
        public bool OnTow { get; private set; }
        public float Airspeed { get; private set; }     // Knots
        public float Altitude { get; private set; }     // Feet
        public float Latitude { get; private set; }     // Degrees
        public float Longitude { get; private set; }

        public bool ASIFailed { get; private set; }
        public bool AltimeterFailed { get; private set; }
        public bool ElectricsFailed { get; private set; }
        public bool PitotFailed { get; private set; }

        public SimStatus(JObject json)
        {
            Running = (bool)json["running"];
            Paused = (bool)json["paused"];
            Crashed = (bool)json["crashed"];
            Slewing = (bool)json["slewing"];
            Resets = (int)json["resets"];
            Engines = (int)json["engines"];
            OnGround = (bool)json["on_ground"];
            OnTow = (bool)json["on_tow"];
            Airspeed = (float)json["airspeed"];
            Altitude = (float)json["altitude"];
            Latitude = (float)json["latitude"];
            Longitude = (float)json["longitude"];

            JToken failures = json["failures"];         // 0 if working
            ASIFailed = (int)failures["airspeed"] != 0;
            AltimeterFailed = (int)failures["altimeter"] != 0;
            ElectricsFailed = (int)failures["electrical"] != 0;
            PitotFailed = (int)failures["pitot"] != 0;
        }
    }
}
