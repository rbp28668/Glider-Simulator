using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{
    // State of the winch, from P3DControl's winch/status command.
    class WinchStatus
    {
        // Values of Stage. See LaunchController::Stage in the flight model.
        public const int STAGE_IDLE = 0;
        public const int STAGE_ALL_OUT = 5;

        public bool Available { get; private set; }     // The winch glider is running
        public bool Ready { get; private set; }         // Parked and able to launch
        public int Stage { get; private set; }
        public string StageName { get; private set; }
        public int Power { get; private set; }          // Percent asked for
        public int Throttle { get; private set; }       // Percent the winch is giving now
        public int Tension { get; private set; }        // Newtons

        public bool IsLaunching { get { return Stage != STAGE_IDLE; } }
        public bool HasPower { get { return Stage >= STAGE_ALL_OUT; } }

        public WinchStatus(JObject json)
        {
            Available = (bool)json["available"];
            Ready = (bool)json["ready"];
            Stage = (int)json["stage"];
            StageName = (string)json["stage_name"];
            Power = (int)json["power"];
            Throttle = (int)json["throttle"];
            Tension = (int)json["tension"];
        }
    }
}
