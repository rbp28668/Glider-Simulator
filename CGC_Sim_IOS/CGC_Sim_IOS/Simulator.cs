using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Diagnostics;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{


    // Starts and closes P3D. Everything else goes through P3DControl, see SimRestConnection.
    class Simulator
    {
        private const string PROCESS_NAME = "Prepar3D";
        // How long P3D is given to close by itself.
        private static readonly TimeSpan CLOSING_TIME = TimeSpan.FromSeconds(10);

        public static bool IsP3DRunning
        {
            get { return Process.GetProcessesByName(PROCESS_NAME).Length > 0; }
        }

        public void StartP3D(string initialScenario)
        {
            string args = "";
            if (initialScenario != "")
            {
                args = "-fxml: " + initialScenario;
                if (initialScenario.Contains(" "))
                {
                    args = "\"" + args + "\"";  // around all of it, as in the SDK documentation
                }
            }
            Process.Start(StationSettings.P3DProgram, args);
        }

        // Asks P3D to quit, through P3DControl. If that doesn't work, closes its window instead.
        public async Task CloseP3D(SimRestConnection simRest)
        {
            if (!IsP3DRunning) return;

            if (await simRest.CMD_Close_P3D().ConfigureAwait(false))
            {
                Stopwatch waiting = Stopwatch.StartNew();
                while (waiting.Elapsed < CLOSING_TIME)
                {
                    await Task.Delay(500).ConfigureAwait(false);
                    if (!IsP3DRunning) return;
                }
            }

            Console.WriteLine("P3D didn't close, so closing its window");
            foreach (Process process in Process.GetProcessesByName(PROCESS_NAME))
            {
                process.CloseMainWindow();
            }
        }
    }

    class SimRestConnection
    {
        // Replies normally take a few milliseconds.
        private static readonly TimeSpan REPLY_TIMEOUT = TimeSpan.FromSeconds(5);
        // How long a command can wait for earlier ones before it's too late to be worth sending.
        private static readonly TimeSpan MAX_WAIT = TimeSpan.FromSeconds(2);

        HttpClient client = new HttpClient();
        private readonly object commandLock = new object();
        private Task lastCommand = Task.CompletedTask;
        private volatile bool answering = true;  // did P3DControl answer the last request?

        // Why there's no status, in words for the instructor.
        public string StatusProblem { get; private set; } = "";
        public bool OutOfDate { get; private set; } = false;    // P3DControl answers, but doesn't give a status

        public SimRestConnection()
        {
            // Update port # in the following line. 
            //client.BaseAddress = new Uri("http://localhost/p3dapi/"); 
            //client.DefaultRequestHeaders.Accept.Clear(); 
            //client.DefaultRequestHeaders.Accept.Add( 
            //    new MediaTypeWithQualityHeaderValue("application/json")); 
        }

        ~SimRestConnection()
        {

        }

        // Sends a command: { handler, command, "name=value", ... }. Commands are sent one at a time in
        // the order they were given, because separate web requests can overtake each other.
        // Returns P3DControl's reply, or null if there wasn't one. The caller can ignore the result.
        public Task<dynamic> RunCmdAsync(string[] args)
        {
            lock (commandLock)
            {
                Task<dynamic> command = RunAfter(lastCommand, args);
                lastCommand = command;
                return command;
            }
        }

        private async Task<dynamic> RunAfter(Task previous, string[] args)
        {
            Stopwatch waiting = Stopwatch.StartNew();
            await previous.ConfigureAwait(false);  // never fails, as Send catches everything
            if (waiting.Elapsed > MAX_WAIT)
            {
                // P3DControl stopped answering for a while. Don't send it a backlog of old button presses.
                Console.WriteLine("Too late to send " + string.Join("/", args.Take(2)));
                return null;
            }
            return await Send(args, true).ConfigureAwait(false);
        }

        // Asks for information, without waiting for any commands. For things that are read regularly
        // or slowly, where the order doesn't matter.
        public Task<dynamic> QueryAsync(string[] args)
        {
            return Send(args, false);
        }

        private async Task<dynamic> Send(string[] args, bool isCommand)
        {
            string name = string.Join("/", args.Take(2));
            using (var timeout = new CancellationTokenSource(REPLY_TIMEOUT))
            {
                try
                {
                    dynamic response;
                    using (HttpResponseMessage reply = await client.GetAsync(BuildUrl(args), timeout.Token).ConfigureAwait(false))
                    {
                        reply.EnsureSuccessStatusCode();
                        response = JsonConvert.DeserializeObject(await reply.Content.ReadAsStringAsync().ConfigureAwait(false));
                    }
                    answering = true;
                    if (isCommand && response != null && (string)response.status != "OK")
                    {
                        Console.WriteLine("P3DControl refused " + name + ": " + (string)response.reason);
                    }
                    return response;
                }
                catch (Exception ex)
                {
                    // Queries repeat several times a second, so only report the first failure.
                    if (isCommand || answering)
                    {
                        string reason = ex is OperationCanceledException ? "no reply in time" : ex.Message;
                        Console.WriteLine("P3DControl didn't do " + name + ": " + reason);
                    }
                    answering = false;
                    return null;
                }
            }
        }

        // P3DControl only decodes values, so only they are encoded.
        private static string BuildUrl(string[] args)
        {
            if (args.Length < 2) throw new ArgumentException("Need at least a handler and a command");
            string url = StationSettings.P3DControlUrl + args[0] + "/" + args[1];
            string separator = "?";
            foreach (string parameter in args.Skip(2))
            {
                int equals = parameter.IndexOf('=');
                if (equals < 0) throw new ArgumentException("Parameter should be name=value: " + parameter);
                url += separator + parameter.Substring(0, equals + 1) + Uri.EscapeDataString(parameter.Substring(equals + 1));
                separator = "&";
            }
            return url;
        }

        // Runs a command and returns whether P3DControl accepted it. If not, the reason has been logged.
        private async Task<bool> Accepted(params string[] cmd)
        {
            JObject response = (await RunCmdAsync(cmd)) as JObject;
            return response != null && (string)response["status"] == "OK";
        }

        // Sends a P3D event to the user's aircraft.
        public Task<bool> CMD_Event(string name)
        {
            return Accepted("cmd", name);
        }

        // File names are relative to P3D's documents folder. The extension is optional.
        public Task<bool> CMD_Scenario_Load(string file)
        {
            return Accepted("scenario", "load", "file=" + file);
        }

        public Task<bool> CMD_Scenario_Save(string file, string title)
        {
            return Accepted("scenario", "save", "file=" + file, "title=" + title);
        }

        // Tells P3D to quit. Doesn't wait for other commands, as they don't matter any more.
        public async Task<bool> CMD_Close_P3D()
        {
            string[] cmd = { "cmd", "ABORT" };
            JObject response = (await QueryAsync(cmd).ConfigureAwait(false)) as JObject;
            return response != null && (string)response["status"] == "OK";
        }

        // Lists the scenarios or scripts (the handler) whose names start with the filter. The list is empty
        // if P3DControl couldn't read them. Returns null if there was no reply.
        public async Task<JArray> CMD_List(string handler, string filter)
        {
            string[] cmd = { handler, "list", "filter=" + filter };
            JObject response = (await QueryAsync(cmd)) as JObject;
            if (response == null) return null;
            if ((string)response["status"] != "OK")
            {
                Console.WriteLine("Unable to list the " + handler + "s: " + (string)response["reason"]);
            }
            return response["entries"] as JArray ?? new JArray();
        }

        // Gets something else that P3DControl can list, from the named part of its reply. If it can't be
        // listed then says why, using the description, and returns null.
        public async Task<JArray> CMD_List_Of(string handler, string command, string field, string description)
        {
            string[] cmd = { handler, command };
            JObject response = (await QueryAsync(cmd)) as JObject;
            string problem;
            if (response == null)
            {
                problem = "no reply from P3DControl";
            }
            else if ((string)response["status"] != "OK")
            {
                problem = (string)response["reason"];
            }
            else
            {
                JArray list = response[field] as JArray;
                if (list != null) return list;
                problem = "P3DControl's reply didn't include them";
            }
            Console.WriteLine("Unable to list the " + description + ": " + problem);
            return null;
        }

        public void CMD_Position_Back(int count=10)
        {
            string[] cmd = { "position", "back", "count=" + count.ToString() };
            RunCmdAsync(cmd);
        }

        public void CMD_Position_Set(int count = 1)
        {
            string[] cmd = { "position", "set", "count=" + count.ToString() };
            RunCmdAsync(cmd);
        }

        public void CMD_Engine_Auto_Start()
        {

            string[] cmd = { "cmd", "ENGINE_AUTO_START" };
            dynamic response = RunCmdAsync(cmd);
        }

        public void CMD_Engine_Auto_Stop()
        {

            string[] cmd = { "cmd", "ENGINE_AUTO_SHUTDOWN" };
            dynamic response = RunCmdAsync(cmd);
        }

        public void CMD_Throttle_Set(int count = 0)
        {
            string[] cmd = { "cmd", "THROTTLE_SET", "value=" + count.ToString() };
            RunCmdAsync(cmd);
        }

        // Returns null if P3DControl didn't give one. StatusProblem then says why.
        public async Task<SimStatus> CMD_Sim_Status()
        {
            try
            {
                string[] cmd = { "sim", "status" };
                JObject response = await QueryAsync(cmd);
                if (response == null)
                {
                    StatusProblem = "P3DControl isn't answering.";
                    OutOfDate = false;
                    return null;
                }
                if ((string)response["status"] == "OK")
                {
                    OutOfDate = false;
                    return new SimStatus(response);
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine("Sim status: " + ex.Message);
            }
            StatusProblem = "P3DControl is out of date.";  // it doesn't know the command, or left something out
            OutOfDate = true;
            return null;
        }

        // Returns null if P3DControl couldn't get it.
        public async Task<SurfaceWind> CMD_Weather_Here()
        {
            try
            {
                string[] cmd = { "weather", "here" };
                JObject response = await QueryAsync(cmd);
                return (response != null && (string)response["status"] == "OK") ? new SurfaceWind(response) : null;
            }
            catch (Exception ex)
            {
                Console.WriteLine("Wind: " + ex.Message);
                return null;
            }
        }

        // Sets the surface wind everywhere, and removes any winds aloft. Leaves the turbulence as it is if null.
        public Task<bool> CMD_Weather_Set_Wind(int direction, int speed, int gust, string turbulence)
        {
            List<string> cmd = new List<string> { "weather", "set_wind", "direction=" + direction, "speed=" + speed, "gust=" + gust };
            if (turbulence != null)
            {
                cmd.Add("turbulence=" + turbulence);
            }
            return Accepted(cmd.ToArray());
        }

        // Returns null if there was no reply from P3DControl.
        public async Task<WinchStatus> CMD_Winch_Status()
        {
            try
            {
                string[] cmd = { "winch", "status" };
                JObject response = await QueryAsync(cmd);
                return (response != null && (string)response["status"] == "OK") ? new WinchStatus(response) : null;
            }
            catch (Exception ex)
            {
                Console.WriteLine("Winch status: " + ex.Message);
                return null;
            }
        }

        // Runs a winch command with an optional "name=value". Returns null if it worked, otherwise why it didn't.
        public async Task<string> CMD_Winch(string command, string parameter = null)
        {
            try
            {
                string[] cmd = parameter == null ? new string[] { "winch", command } : new string[] { "winch", command, parameter };
                JObject response = await RunCmdAsync(cmd);
                if (response == null) return "No reply from P3DControl";
                return (string)response["status"] == "OK" ? null : (string)response["reason"];
            }
            catch (Exception ex)
            {
                return ex.Message;
            }
        }

        public async Task<int> CMD_Position_Available()
        {
            int length = 0;
            try
            {
                string[] cmd = { "position", "available" };
                dynamic response = await QueryAsync(cmd);
                Newtonsoft.Json.Linq.JObject jRep = response;
                if (jRep.Count > 0)
                {
                    string val1 = (string)jRep["status"];
                    length = (int)jRep["length"];
                }
            }
            catch (Exception ex)
            {
            }
            return length;
        }

        public void CMD_Position_Clear_History()
        {
            int length = 0;
            try
            {
                string[] cmd = { "position", "clear" };
                RunCmdAsync(cmd);
            }
            catch (Exception ex)
            {
            }
        }

    }
}