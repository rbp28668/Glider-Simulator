using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{
    // Wind at the glider, from P3DControl's weather/here command.
    class SurfaceWind
    {
        public int Direction { get; private set; }      // Degrees that it blows from. 0 if variable.
        public int Speed { get; private set; }          // Knots
        public int Gust { get; private set; }           // Knots, or 0 for no gusts
        public string Turbulence { get; private set; }  // N, L, M, H or S

        public SurfaceWind(JObject json)
        {
            Direction = (int)json["direction"];
            Speed = (int)json["speed"];
            Gust = (int)json["gust"];
            Turbulence = (string)json["turbulence"];
        }
    }
}
