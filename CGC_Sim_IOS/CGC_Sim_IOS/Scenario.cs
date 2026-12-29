using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{
    // A scenario in P3D's documents folder, from P3DControl's scenario/list command.
    class Scenario
    {
        // Only scenarios for the station start with this. They're named IOS_<airfield>_<description>.fxml
        public const string PREFIX = "IOS_";

        public string FileName { get; private set; }    // without a folder
        public string Title { get; private set; }
        public string Description { get; private set; }

        public string Airfield
        {
            get { return AirfieldOf(FileName); }
        }

        public string Text
        {
            get { return Title + " : " + Description; }
        }

        public Scenario(JToken json)
        {
            FileName = (string)json["filename"];
            Title = (string)json["title"];
            Description = (string)json["description"];
        }

        // The airfield in a scenario's file name, or an empty string if it isn't one of the station's.
        public static string AirfieldOf(string fileName)
        {
            string name = System.IO.Path.GetFileName(fileName);
            return name.StartsWith(PREFIX) ? name.Split('_')[1] : "";
        }
    }
}
