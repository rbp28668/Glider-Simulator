using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Collections.ObjectModel;
using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{
    public enum LuaScriptType
    {
        Undefined,
        Aerotow,
    }

    class LuaScriptManager
    {
        private ObservableCollection<LuaScriptFile> scriptFiles = new ObservableCollection<LuaScriptFile>();
        private ObservableCollection<LuaScriptFile> scriptAerotowFiles = new ObservableCollection<LuaScriptFile>();

        public ObservableCollection<LuaScriptFile> LuaScriptFiles
        {
            get
            {
                return scriptFiles;
            }
        }

        public ObservableCollection<LuaScriptFile> AerotowScriptFiles
        {
            get
            {
                return scriptAerotowFiles;
            }
        }

        // Takes the scripts from P3DControl's script/list command. Their names are IOS_<type>_<description>.lua
        public void BuildScriptList(JArray entries)
        {
            scriptFiles.Clear();
            scriptAerotowFiles.Clear();

            foreach (JToken entry in entries)
            {
                string fileName = (string)entry["filename"];
                string[] words = fileName.Split('_');
                if (words[0] == "IOS" && words.Length > 2)
                {
                    bool aerotow = words[1] == "Aerotow";
                    LuaScriptFile item = new LuaScriptFile(fileName, words[2], aerotow ? LuaScriptType.Aerotow : LuaScriptType.Undefined);
                    scriptFiles.Add(item);
                    if (aerotow)
                    {
                        scriptAerotowFiles.Add(item);
                    }
                }
            }
        }

    }

    public class LuaScriptFile
    {
        public string FileName { get; set; }

        public string Description { get; set; }

        public LuaScriptType Type { get; set; }

        public LuaScriptFile(string name, string description, LuaScriptType type = LuaScriptType.Undefined)
        {
            FileName = name;
            Description = description;
            Type = type;
        }
    }


}
