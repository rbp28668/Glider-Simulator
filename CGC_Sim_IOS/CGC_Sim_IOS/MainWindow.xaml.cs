using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Navigation;
using System.Windows.Shapes;
using System.Windows.Forms;

using System.Runtime.InteropServices;
using System.Diagnostics;
using System.Collections;
using System.IO;
using System.Windows.Interop;
using System.Windows.Threading;
using System.Threading;
using System.Net.Http;
using System.Net.Http.Headers;
using Newtonsoft.Json.Linq;

namespace CGC_Sim_IOS
{

    /// <summary>
    /// Interaction logic for MainWindow.xaml
    /// </summary>
    public partial class MainWindow : Window
    {

        // Define the SetWindowPosFlags enumeration.
        [Flags()]
        internal enum SetWindowPosFlags : uint
        {
            SynchronousWindowPosition = 0x4000,
            DeferErase = 0x2000,
            DrawFrame = 0x0020,
            FrameChanged = 0x0020,
            HideWindow = 0x0080,
            DoNotActivate = 0x0010,
            DoNotCopyBits = 0x0100,
            IgnoreMove = 0x0002,
            DoNotChangeOwnerZOrder = 0x0200,
            DoNotRedraw = 0x0008,
            DoNotReposition = 0x0200,
            DoNotSendChangingEvent = 0x0400,
            IgnoreResize = 0x0001,
            IgnoreZOrder = 0x0004,
            ShowWindow = 0x0040,
        }

        [DllImport("user32.dll")]
        static extern bool SetForegroundWindow(IntPtr hWnd);
        [DllImport("user32.dll")]
        private static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
        [DllImport("user32.dll", SetLastError = true)]
        static extern int GetWindowLong(IntPtr hWnd, int nIndex);
        [DllImport("user32.dll", SetLastError = true)]
        internal static extern bool MoveWindow(IntPtr hWnd, int X, int Y, int nWidth, int nHeight, bool bRepaint);
        [DllImport("user32.dll", SetLastError = true)]
        internal static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, SetWindowPosFlags uFlags);


        public enum GWL
        {
            GWL_WNDPROC = (-4),
            GWL_HINSTANCE = (-6),
            GWL_HWNDPARENT = (-8),
            GWL_STYLE = (-16),
            GWL_EXSTYLE = (-20),
            GWL_USERDATA = (-21),
            GWL_ID = (-12)
        }

        const int WS_MINIMIZE = 0x20000000;
        private Simulator sim = new Simulator();
        private SimRestConnection simRest = new SimRestConnection();
        private int rewindCount = 1;
        private bool rewindActive = false;

        // P3DControl is asked for the status regularly. Changes in it stand in for P3D's notifications.
        private static readonly TimeSpan POLL_INTERVAL = TimeSpan.FromSeconds(1.0 / 6);
        private static readonly TimeSpan SLOW_REPLY = TimeSpan.FromSeconds(2);
        private readonly DispatcherTimer pollTimer = new DispatcherTimer();
        private readonly Stopwatch pollTime = new Stopwatch();
        private bool polling = false;       // waiting for a reply
        private bool connected = false;     // P3DControl gave its status when last asked
        private bool hasConnected = false;  // and has done since P3D started
        private SimStatus status = null;    // the last one, or null if there hasn't been one

        private int throttleSetting = 0;

        private bool trafficTabInit = false;
        private string lastTabName = "";

        private float fieldHeight = 0.0f;

        private Thread closeWinchXDialog = null;

        private List<Scenario> Scenarios = new List<Scenario>();
        private bool loadingLists = false;
        private string selectedAirfield = "";   // reflects the currently selected airfield on the scenarios tab
        private string activeAirfield = "";     // the airfield / runway for the currently loaded scenario - used to filter up by IGC traffic files

        private List<TrafficSpeed> trafficSpeeds = new List<TrafficSpeed>();
        private List<TrafficRange> trafficRanges = new List<TrafficRange>();
        private List<TrafficHeight> trafficHeights = new List<TrafficHeight>();
        private List<TrafficHeading> trafficHeadings = new List<TrafficHeading>();
        private List<WeatherTheme> weatherThemes = new List<WeatherTheme>();
        private List<WeatherTurbulance> weatherTurbulances = new List<WeatherTurbulance>();

        private bool updatingWeatherControls = false;
        private int windVersion = 0;    // changes when the wind is asked for or altered, so that late replies can be ignored


        Process procKeyboard = null;



        private Scenario selectedScenario = null;
        private bool closed = false;

        private bool simPausedOnStartingSlew = false;

        // The status takes a moment to catch up with slew being turned on or off, so until it has
        // use what was asked for.
        private bool requestedSlew = false;
        private DateTime requestedSlewUntil = DateTime.MinValue;

        private List<String> Traffic_Aircraft = new List<String>();
        private string traffic_Aircraft = "";


        const int SW_SHOWMINNOACTIVE = 7;

        private IgcManager igcManager = new IgcManager();
        private LuaScriptManager luaScriptManager = new LuaScriptManager();

        private bool activated = false;
        TextBoxOutputter outputter;

        // Register WPF window
        public MainWindow()
        {
            InitializeComponent();
            winchPanel.Init(simRest);
            outputter = new TextBoxOutputter(TestBox);
            trafficSpeeds.Add(new TrafficSpeed(50));
            trafficSpeeds.Add(new TrafficSpeed(75));
            trafficSpeeds.Add(new TrafficSpeed(100));
            trafficSpeeds.Add(new TrafficSpeed(150));
            trafficSpeeds.Add(new TrafficSpeed(200));
            trafficSpeeds.Add(new TrafficSpeed(300));
            trafficSpeeds.Add(new TrafficSpeed(400));

            trafficRanges.Add(new TrafficRange(0.25f));
            trafficRanges.Add(new TrafficRange(0.5f));
            trafficRanges.Add(new TrafficRange(0.75f));
            for (float range=1; range <=10; range++)
            {
                trafficRanges.Add(new TrafficRange(range));
            }

            trafficHeights.Add(new TrafficHeight(1000));
            trafficHeights.Add(new TrafficHeight(500));
            trafficHeights.Add(new TrafficHeight(250));
            trafficHeights.Add(new TrafficHeight(100));
            trafficHeights.Add(new TrafficHeight(50));
            trafficHeights.Add(new TrafficHeight(0));
            trafficHeights.Add(new TrafficHeight(-50));
            trafficHeights.Add(new TrafficHeight(-100));
            trafficHeights.Add(new TrafficHeight(-250));
            trafficHeights.Add(new TrafficHeight(-500));
            trafficHeights.Add(new TrafficHeight(-1000));

            for (int heading = -180; heading <= 180; heading += 10)
            {
                trafficHeadings.Add(new TrafficHeading(heading));
            }


            weatherTurbulances.Add(new WeatherTurbulance("N"));
            weatherTurbulances.Add(new WeatherTurbulance("L"));
            weatherTurbulances.Add(new WeatherTurbulance("M"));
            weatherTurbulances.Add(new WeatherTurbulance("H"));
            weatherTurbulances.Add(new WeatherTurbulance("S"));

            comboWindTurbulance.ItemsSource = weatherTurbulances;
            comboWindTurbulance.DisplayMemberPath = "Description";
            comboWindTurbulance.SelectedValuePath = "MetarLetter";
            comboAerotows.ItemsSource = luaScriptManager.AerotowScriptFiles;
            comboAerotows.DisplayMemberPath = "Description";
            comboAerotows.SelectedValuePath = "FileName";
            Button_Session.Visibility = Visibility.Hidden;
            sessionPayingAccountCombo.Visibility = Visibility.Hidden;

#if (DEBUG)
#else
            Console.SetOut(outputter);
#endif

        }

        private void Window_Closed(object sender, EventArgs e)
        {
            closed = true;
            pollTimer.Stop();
#if (DEBUG)
#else
            // Run separately, as this thread has to wait for it: the program ends when this returns.
            try
            {
                Task.Run(() => sim.CloseP3D(simRest)).Wait(TimeSpan.FromSeconds(20));
            }
            catch (Exception ex)
            {
                Console.WriteLine("Unable to close P3D: " + ex.Message);    // shutting down will
            }

            var psi = new ProcessStartInfo("shutdown", "/s /t 30");
            psi.CreateNoWindow = true;
            psi.UseShellExecute = false;
            Process.Start(psi);
#endif
        }

        #region CGCWindows

        private void closeWinchXDialogTask(object obj)
        {
            bool closed = false;
            int loopCount = 0;
            int time = 5000;
            do
            {
                Process[] p = Process.GetProcessesByName("WinchX");
                if (p.Count() > 0)
                {
                    // check that it's not the main WinchX! dialog showing
                    if (!p[0].MainWindowTitle.Contains("!"))
                    {
                        SetForegroundWindow(p[0].MainWindowHandle);
                        SendKeys.SendWait("N");
                        Console.WriteLine("WinchX dialog closed");
                    }
                    closed = true;
                    time = 15000;
                }
                Thread.Sleep(time);
                loopCount++;
            } while (true);
        }

        private void minimiseTask(object obj)
        {
            string processName = (string)obj;
            int loop = 0;
            int numToMinimise = 1;
            if (processName == "P3DInstruments")
            {
                numToMinimise++;
            }
            while (numToMinimise > 0 && loop < 10)
            {
                Process[] pArray = Process.GetProcessesByName(processName);
                foreach(Process p in pArray)
                {
                    var handle = p.MainWindowHandle;
                    // Check if Window is already
                    int style = GetWindowLong(p.MainWindowHandle, (int)GWL.GWL_STYLE);
                    if (!((style & WS_MINIMIZE) == WS_MINIMIZE))
                    {
                        //It's not minimized
                        ShowWindow(handle, SW_SHOWMINNOACTIVE);
                        Console.WriteLine(processName + " minimised");
                        numToMinimise--;
                    }
                 }
                Thread.Sleep(5000);
                loop++;
            }
            Console.WriteLine(processName + " exiting");
        }

        #endregion

        // Starts P3D if it isn't running. P3D starts P3DControl, and PollP3DControl then connects to it.
        private void LaunchP3D()
        {
            if (Simulator.IsP3DRunning)
            {
                Console.WriteLine("P3D is already running");
                return;
            }

            string scenario = StationSettings.DefaultScenario;
            Console.WriteLine(scenario == "" ? "Starting P3D. There's no DefaultScenario in the station's settings." : "Starting P3D with " + scenario);
            try
            {
                sim.StartP3D(scenario);
                activeAirfield = Scenario.AirfieldOf(scenario);
            }
            catch (Exception ex)
            {
                // Carry on, as P3D can still be started by hand.
                Console.WriteLine("Unable to start " + StationSettings.P3DProgram + ": " + ex.Message);
            }

            if (closeWinchXDialog == null)
            {
                closeWinchXDialog = StartHelper(closeWinchXDialogTask, null);
            }
            StartHelper(minimiseTask, "P3DControl");
            StartHelper(minimiseTask, "P3DInstruments");
            StartHelper(minimiseTask, "P3DToPDA");
        }

        // Background threads end with the program.
        private static Thread StartHelper(ParameterizedThreadStart task, string parameter)
        {
            Thread thread = new Thread(task);
            thread.IsBackground = true;
            thread.Start(parameter);
            return thread;
        }

        // Sends an event to the user's aircraft, through P3DControl. The event must be in P3DControl's list
        // (P3DEventCommand.cpp). Does nothing if P3DControl isn't answering. Returns whether it was sent.
        private Task<bool> SendEvent(string simEvent)
        {
            if (!connected)
            {
                Console.WriteLine("Not connected to P3DControl, so can't send " + simEvent);
                return Task.FromResult(false);
            }
            return simRest.CMD_Event(simEvent);
        }

        #region Status

        private void PollTimer_Tick(object sender, EventArgs e)
        {
            // Only one request at a time, so that they can't pile up if P3DControl stops answering.
            if (!polling)
            {
                PollP3DControl();
            }
            else if (connected && pollTime.Elapsed > SLOW_REPLY)
            {
                textConnection.Text = "P3DControl is slow to answer.";
            }

            if (TabWinch.IsSelected)
            {
                winchPanel.Refresh();
            }
        }

        private async void PollP3DControl()
        {
            polling = true;
            pollTime.Restart();
            try
            {
                SimStatus latest = await simRest.CMD_Sim_Status();
                if (closed) return;
                if (latest != null)
                {
                    ShowStatus(latest);
                }
                else
                {
                    ShowNoStatus();
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine("Problem showing the status: " + ex.Message);
            }
            finally
            {
                polling = false;
            }
        }

        private void ShowStatus(SimStatus latest)
        {
            SimStatus last = status;
            bool wasConnected = connected;
            status = latest;
            connected = true;
            hasConnected = true;
            textConnection.Text = "";

            if (last == null || latest.Running != last.Running)
            {
                Console.WriteLine(latest.Running ? "Sim running" : "Sim stopped");
            }
            if (last == null || latest.Paused != last.Paused)
            {
                Console.WriteLine(latest.Paused ? "Sim Paused" : "Sim Un-Paused");
                Button_Pause.Content = latest.Paused ? "Run" : "Pause";
                RewindConfigure(latest.Paused);
            }
            if (last != null && latest.Crashed && !last.Crashed)
            {
                Console.WriteLine("Crashed");
            }
            if (last != null && latest.Resets != last.Resets)
            {
                Console.WriteLine("Reset");
                ClearFailures();
                Label_Rewind.Content = "";
                SetFieldHeight();
            }

            if (latest.OnGround)
            {
                fieldHeight = latest.Altitude;
            }
            UpdateInstruments();
            UpdateEngineControls();
            UpdateFailureButtons();

            if (!wasConnected)
            {
                Console.WriteLine("Connected to P3DControl");
                LoadLists();
                ShowTab(tabControl.SelectedItem as TabItem);
            }
        }

        private void ShowNoStatus()
        {
            if (connected)
            {
                Console.WriteLine(simRest.StatusProblem);
            }
            connected = false;

            bool running = Simulator.IsP3DRunning;
            if (!running && hasConnected)
            {
                Console.WriteLine("Prepar3D has exited");
                hasConnected = false;
            }

            if (hasConnected || simRest.OutOfDate)
            {
                textConnection.Text = simRest.StatusProblem + " Pause and most other buttons won't work.";
            }
            else
            {
                textConnection.Text = running ? "Waiting for P3DControl, which starts with P3D." : "Waiting for P3D";
            }
            textAirspeed.Text = "-";
            textAltitude.Text = "-";
        }

        #endregion

        private void Button_Launch_P3D_Click(object sender, RoutedEventArgs e)
        {
            LaunchP3D();
        }

        private async void Button_Kill_PSD_Click(object sender, RoutedEventArgs e)
        {
            await sim.CloseP3D(simRest);
        }

        private void Button_Engine_Start_Click(object sender, RoutedEventArgs e)
        {
            simRest.CMD_Engine_Auto_Start();
            //HRESULT hr = SimConnect_TransmitClientEvent(p3d->getHandle(), SIMCONNECT_OBJECT_ID_USER, event, 0, SIMCONNECT_GROUP_PRIORITY_HIGHEST, SIMCONNECT_EVENT_FLAG_GROUPID_IS_PRIORITY);
        }

        private void Button_Engine_Stop_Click(object sender, RoutedEventArgs e)
        {
            simRest.CMD_Engine_Auto_Stop();
        }

        private void UpdateInstruments()
        {
            textAirspeed.Text = ((int)status.Airspeed).ToString();
            if (fieldHeight == 0)
            {
                textBlock2.Text = "Altitude QNH";
            }
            else
            {
                textBlock2.Text = "Altitude QFE";
            }
            textAltitude.Text = ((int)status.Altitude - (int)fieldHeight).ToString();
       }

        #region scenarios

        private void ComboAirfields_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            ShowScenariosForAirfield();
        }

        private void ShowScenariosForAirfield()
        {
            selectedAirfield = comboAirfields.SelectedItem as string ?? "";
            listScenariosForAirField.Items.Clear();
            foreach (Scenario scenario in Scenarios.Where(s => s.Airfield == selectedAirfield))
            {
                ListBoxItem itm = new ListBoxItem();
                itm.Content = scenario.Text;
                itm.Tag = scenario;
                listScenariosForAirField.Items.Add(itm);
            }
        }

        private void ListScenariosForAirField_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (e.AddedItems.Count > 0)
            {
                ListBoxItem toLoad = (ListBoxItem)e.AddedItems[0];
                selectedScenario = (Scenario)toLoad.Tag;
            }
            else
                selectedScenario = null;
        }

        private async void Button_Load_Scenario_Click(object sender, RoutedEventArgs e)
        {
            if (selectedScenario != null)
            {
                // P3D looks in its documents folder, which is where the list came from.
                string scenarioFileName = selectedScenario.FileName;
                string airfield = selectedAirfield;  // could change while waiting for the reply
                if (connected)
                {
                    simRest.CMD_Position_Clear_History();
                    if (await simRest.CMD_Scenario_Load(scenarioFileName))
                    {
                        ClearFailures();
                        activeAirfield = airfield;
                        SetFieldHeight();
                    }
                }
            }
        }

        // Gets the scenarios and scripts from P3DControl. Keeps trying while it's connected.
        private async void LoadLists()
        {
            if (loadingLists) return;
            loadingLists = true;
            try
            {
                while (connected && !closed)
                {
                    JArray scenarios = await simRest.CMD_List("scenario", Scenario.PREFIX);
                    JArray scripts = await simRest.CMD_List("script", "IOS_");
                    if (scenarios != null && scripts != null)
                    {
                        ShowScenarios(scenarios.Select(entry => new Scenario(entry)).Where(s => s.Airfield != "").ToList());
                        ShowScripts(scripts);
                        return;
                    }
                    await Task.Delay(5000);
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine("Unable to list the scenarios and scripts: " + ex.Message);
            }
            finally
            {
                loadingLists = false;
            }
        }

        private void ShowScenarios(List<Scenario> latest)
        {
            // After reconnecting they're usually the same, so leave the instructor's choice alone.
            Func<Scenario, string> all = s => s.FileName + s.Text;
            if (latest.Select(all).SequenceEqual(Scenarios.Select(all))) return;

            Scenarios = latest;
            string airfield = selectedAirfield;
            List<string> airfields = Scenarios.Select(s => s.Airfield).Distinct().ToList();
            comboAirfields.ItemsSource = airfields;
            if (!airfields.Contains(airfield))
            {
                airfield = Scenario.AirfieldOf(StationSettings.DefaultScenario);
            }
            comboAirfields.SelectedItem = airfield;     // nothing if it isn't there
            ShowScenariosForAirfield();                 // in case the airfield is the same, but not its scenarios
        }

        private void ShowScripts(JArray scripts)
        {
            string selected = comboAerotows.SelectedValue as string;
            luaScriptManager.BuildScriptList(scripts);
            comboAerotows.SelectedValue = selected;
            if (comboAerotows.SelectedIndex == -1)
            {
                comboAerotows.SelectedIndex = 0;
            }
        }

        #endregion
        
        #region Aerotows

        private void Button_Request_Aerotow_Click(object sender, RoutedEventArgs e)
        {
            if (status == null || !status.OnTow)
            {
                simRest.CMD_Position_Clear_History();
                if (comboAerotows.SelectedIndex == -1)
                {
                    SendEvent("TOW_PLANE_REQUEST");
                }
                else
                {
                    LuaScriptFile item = (LuaScriptFile)comboAerotows.SelectedItem;
                    string[] cmd = { "script", "run", "script=" + item.FileName };
                    dynamic response = simRest.RunCmdAsync(cmd);
                }
            }
            else
            {
                // Tug waves us off
                string[] cmd = { "tug", "wave"};
                dynamic response = simRest.RunCmdAsync(cmd);
            }
        }

        public void UpdateEngineControls()
        {
            Visibility visibility = status.Engines > 0 ? Visibility.Visible : Visibility.Hidden;
            Button_Engine_Start.Visibility = visibility;
            Button_Engine_Stop.Visibility = visibility;
            Slider_Throttle.Visibility = visibility;
            Button_Throttle_Min.Visibility = visibility;
            Button_Throttle_Decrease.Visibility = visibility;
            Button_Throttle_Increase.Visibility = visibility;
            Button_Throttle_Max.Visibility = visibility;

            if (status.OnTow)
                Button_Request_Aerotow.Content = "Waggle tugs wings";
            else
                Button_Request_Aerotow.Content = "Request Aerotow";
        }

        #endregion

        #region igcTraffic


       private void BtnIGCTraffic_Launch_Click(object sender, RoutedEventArgs e)
       {
            bool loop = false;
            foreach (IGCFile igcFile in listIGCTraffic.SelectedItems)
            {
                igcManager.LaunchIGCTraffic(simRest, igcFile, loop);
            }
            listIGCTraffic.UnselectAll();
        }

        private void BtnIGCTraffic_Loop_Click(object sender, RoutedEventArgs e)
        {
            bool loop = true;
            foreach(IGCFile igcFile in listIGCTraffic.SelectedItems)
            {
                igcManager.LaunchIGCTraffic(simRest, igcFile, loop);
            }
            listIGCTraffic.UnselectAll();
        }

        private void BtnIGCTraffic_Clear_Click(object sender, RoutedEventArgs e)
        {
            igcManager.ClearTraffic(simRest);
        }

        #endregion


        #region weather

        // Shows the wind at the glider. Keeps trying while the weather tab is showing.
        private async Task RequestWeather()
        {
            int version = ++windVersion;
            Button_Set_Weather.IsEnabled = false;
            bool reported = false;
            while (connected && !closed && TabWeather.IsSelected && version == windVersion)
            {
                SurfaceWind wind = await simRest.CMD_Weather_Here();
                if (version != windVersion) return;     // the instructor has already changed it
                if (wind != null)
                {
                    UpdateWeatherControls(wind);
                    return;
                }
                if (!reported)
                {
                    Console.WriteLine("Unable to get the wind yet");
                    reported = true;
                }
                await Task.Delay(2000);
            }
        }

        private void Window_Initialized(object sender, EventArgs e)
        {
        }

        private void Window_Activated(object sender, EventArgs e)
        {
            // Called when window actual exists
            if (!activated)
            {
                activated = true;
                activeAirfield = Scenario.AirfieldOf(StationSettings.DefaultScenario);  // P3D may already be running
                Slider_Throttle.Minimum = 0;
                Slider_Throttle.Maximum = 16383;
                Slider_Throttle.Value = 0;

                pollTimer.Interval = POLL_INTERVAL;
                pollTimer.Tick += PollTimer_Tick;
                pollTimer.Start();

                LaunchP3D();
            }
        }

        private async void BuildWeatherThemesList()
        {
            try
            {
                weatherThemes.Clear();
                string[] cmd = { "weather", "themes" };
                dynamic response = await simRest.RunCmdAsync(cmd);
                Newtonsoft.Json.Linq.JObject jRep = response;
                if (jRep.Count > 0)
                {
                    string val1 = (string)jRep["status"];
                    Newtonsoft.Json.Linq.JToken jToken = jRep["themes"];
                    var themes = jToken.Children();
                    foreach (var item in themes)
                    {
                        string name = (string)item["name"];
                        string title = (string)item["title"];
                        string description = (string)item["description"];
                        WeatherTheme wItem = new WeatherTheme(name, title, description);
                        weatherThemes.Add(wItem);
                    }

                }
                listWeatherThemes.ItemsSource = weatherThemes;
                listWeatherThemes.DisplayMemberPath = "Text";
                listWeatherThemes.SelectedValuePath = "Name";
            }
            catch (Exception ex)
            {
            }
        }

        private void ListWeatherThemes_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            //Button_Set_Weather_Theme.IsEnabled = true;
        }


        private async void Button_Set_Weather_Click(object sender, RoutedEventArgs e)
        {
            if (!connected) return;
            int version = ++windVersion;
            Button_Set_Weather.IsEnabled = false;
            bool accepted = await simRest.CMD_Weather_Set_Wind((int)sldWind_0_Dir.Value, (int)sldWind_0_Spd.Value,
                (int)sldWind_0_Gst.Value, (string)comboWindTurbulance.SelectedValue);
            if (!accepted && version == windVersion)
            {
                Button_Set_Weather.IsEnabled = true;    // so that it can be tried again
            }
        }

        private void UpdateWeatherControls(SurfaceWind wind)
        {
            updatingWeatherControls = true;
            sldWind_0_Dir.Value = wind.Direction;
            sldWind_0_Spd.Value = wind.Speed;
            sldWind_0_Gst.Value = Math.Max(wind.Gust, wind.Speed);
            comboWindTurbulance.SelectedValue = wind.Turbulence;
            updatingWeatherControls = false;
        }

        // The instructor has changed one of the controls.
        private void WindAltered()
        {
            if (!updatingWeatherControls)
            {
                ++windVersion;
                Button_Set_Weather.IsEnabled = true;
            }
        }

        // The gusts can't be less than the speed, so each slider moves the other if necessary.
        private void SldWind_0_Spd_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            WindAltered();
            if (!updatingWeatherControls && sldWind_0_Gst.Value < e.NewValue)
            {
                sldWind_0_Gst.Value = e.NewValue;
            }
        }

        private void SldWind_0_Gst_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            WindAltered();
            if (!updatingWeatherControls && sldWind_0_Spd.Value > e.NewValue)
            {
                sldWind_0_Spd.Value = e.NewValue;
            }
        }

        private void SldWind_0_Dir_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            WindAltered();
        }

        private void ComboWindTurbulance_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            WindAltered();
        }

        #endregion

        async void TabControl_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            System.Windows.Controls.TabControl tabControl = sender as System.Windows.Controls.TabControl; // e.Source could have been used instead of sender as well
            TabItem item = tabControl.SelectedValue as TabItem;

            if (lastTabName != item.Name)
            {
                lastTabName = item.Name;
                await ShowTab(item);
            }
        }

        // Gets what a tab shows. Called when it's selected, and when P3DControl starts answering.
        private async Task ShowTab(TabItem item)
        {
            if (item != null)
            {
                if (item.Name == "TabWeather")
                {
                    await RequestWeather();
                }
                else if (item.Name == "TabTraffic")
                {
                    if (connected)
                    {
                        InitialiseTrafficTab();
                    }
                }
                else if (item.Name == "TabRecordedTraffic")
                {
                    if (connected)
                    {
                        await igcManager.BuildIGCTrafficList(simRest, activeAirfield);
                        listIGCTraffic.ItemsSource = igcManager.IGCFiles;
                        listIGCTraffic.DisplayMemberPath = "Description";
                        listIGCTraffic.SelectedValuePath = "FileName";
                    }
                }
            }
        }

        #region slewing

        private bool IsPaused
        {
            get { return status != null && status.Paused; }
        }

        private bool IsSlewing
        {
            get { return DateTime.UtcNow < requestedSlewUntil ? requestedSlew : status != null && status.Slewing; }
        }

        private void RequestedSlew(bool on)
        {
            requestedSlew = on;
            requestedSlewUntil = DateTime.UtcNow.AddSeconds(1);
        }

        private void Button_Pause_Click(object sender, RoutedEventArgs e)
        {
            if (IsPaused && rewindCount != 1)
            {
                simRest.CMD_Position_Set(rewindCount);  // also unpauses
            }
            else
            {
                SendEvent(IsPaused ? "PAUSE_OFF" : "PAUSE_ON");
            }
        }

        public async void SlewStart()
        {
            if (!connected) return;
            if (!simPausedOnStartingSlew && IsPaused)
            {
                simPausedOnStartingSlew = true;
                SendEvent("PAUSE_OFF");
            }
            if (!IsSlewing)
            {
                RequestedSlew(true);
                if (!await SendEvent("SLEW_ON"))
                {
                    requestedSlewUntil = DateTime.MinValue;  // so that the next press tries again
                }
            }
        }

        public void SlewStop()
        {
            if (!connected) return;
            RequestedSlew(false);
            if (simPausedOnStartingSlew)
            {
                SendEvent("PAUSE_ON");
                simPausedOnStartingSlew = false;
            }
            SendEvent("SLEW_FREEZE");
            SendEvent("SLEW_OFF");
        }

        private void Button_Slew_Left_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStart();
            SendEvent("SLEW_LEFT");

        }

        private void Button_Slew_Forward_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStart();
            SendEvent("SLEW_AHEAD_PLUS");
        }

        private void Button_Slew_Right_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStart();
            SendEvent("SLEW_RIGHT");
        }

        private void Button_Slew_Backwards_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStart();
            SendEvent("SLEW_AHEAD_MINUS");
        }

        private void Button_Slew_Freeze_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStop();
        }

        private void Button_Slew_Up_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStart();
            SendEvent("SLEW_ALTIT_UP_SLOW");
        }

        private void Button_Slew_Down_PreviewMouseDown(object sender, MouseButtonEventArgs e)
        {
            SlewStart();
            SendEvent("SLEW_ALTIT_DN_SLOW");
        }

        #endregion

        private void Button_Release_Cable_Click(object sender, RoutedEventArgs e)
        {
            SendEvent("TOW_PLANE_RELEASE");
        }

        private void Button_Reset_Flight_Click(object sender, RoutedEventArgs e)
        {
            simRest.CMD_Position_Clear_History();
            SendEvent("SITUATION_RESET");
        }

        private void Button_Save_Snapshot_Click(object sender, RoutedEventArgs e)
        {
            if (!connected) return;
            simRest.CMD_Scenario_Save("Temp", "Snapshot");
        }

        private void Button_Recall_Snapshot_Click(object sender, RoutedEventArgs e)
        {
            if (!connected) return;
            simRest.CMD_Position_Clear_History();
            simRest.CMD_Scenario_Load("Temp");
        }

        #region PositionRewind 

        public async Task<dynamic> RewindConfigure(bool paused)
        {
            dynamic response = null;
            try
            {
                if (paused == false && rewindCount != 1)
                {
                    // user has rewound the position
                    Label_Rewind.Content = "";
                }
                Button_Position_Back.IsEnabled = paused;
                Button_Position_Forward.IsEnabled = paused;
                Slider_Position_Rewind.IsEnabled = paused;
                if (paused)
                {
                    int length = await simRest.CMD_Position_Available();
                    response = length;
                    rewindCount = 1;
                    Slider_Position_Rewind.Value = 1;
                    Slider_Position_Rewind.Minimum = 1;
                    Slider_Position_Rewind.Maximum = length;
                    Button_Position_Forward.IsEnabled = false;
                    Label_Rewind.Content = "Rewind : " + (rewindCount - 1).ToString() + " seconds";

                }
            }
            catch (Exception ex)
            {
                // We were unable to connect so let the user know why. 
                System.Console.WriteLine("Rewind Configure\n\n{0}\n\n{1}",
                                         ex.Message, ex.StackTrace);
            }
            return response;
        }


        private void Button_Position_Back_Click(object sender, RoutedEventArgs e)
        {
            rewindCount += 1;
            if (rewindCount > (int)Slider_Position_Rewind.Maximum-1)
            {
                Button_Position_Back.IsEnabled = false;
                rewindCount = (int)Slider_Position_Rewind.Maximum - 1;
            }
            Button_Position_Forward.IsEnabled = true;
           // rewindCount = Math.Max(0, rewindCount);
            Slider_Position_Rewind.Value = rewindCount;
            simRest.CMD_Position_Back(rewindCount);
        }

        private void Button_Position_Forward_Click(object sender, RoutedEventArgs e)
        {
            rewindCount -= 1;
            if (rewindCount<1)
            {
                Button_Position_Forward.IsEnabled = false;
            }
            Button_Position_Back.IsEnabled = true;
            rewindCount = Math.Max(1, rewindCount);
            Slider_Position_Rewind.Value = rewindCount;
            simRest.CMD_Position_Back(rewindCount);
        }

        private void Slider_Position_Rewind_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            if (rewindCount != (int)e.NewValue)
            {
                rewindCount = (int)e.NewValue;
                rewindActive = true;
            }
            Label_Rewind.Content = "Rewind : " + (rewindCount - 1).ToString() + " seconds";
        }

        private void Slider_Position_Rewind_PreviewMouseUp(object sender, MouseButtonEventArgs e)
        {
            if (rewindActive)
            {
                rewindActive = false;
                simRest.CMD_Position_Back(rewindCount);
            }
        }

        #endregion

        private void Button_Freeze_Position_Click(object sender, RoutedEventArgs e)
        {
            SendEvent("FREEZE_LATITUDE_LONGITUDE_TOGGLE");
        }

        #region Failures

        private void ClearFailures()
        {
            string[] cmd = { "failures", "clear" };
            simRest.RunCmdAsync(cmd);
        }

        private void SetFieldHeight()
        {
            fieldHeight = 0;
            if (activeAirfield.StartsWith("Gransden"))
                fieldHeight = 250;
        }

        private void UpdateFailureButtons()
        {
            Button_Fail_ASI.Content = status.ASIFailed ? "Clear ASI" : "Fail ASI";
            Button_Fail_Altimeter.Content = status.AltimeterFailed ? "Clear Altimeter" : "Fail Altimeter";
            Button_Fail_Pitot.Content = status.PitotFailed ? "Clear Pitot" : "Fail Pitot";
            Button_Fail_Electrical.Content = status.ElectricsFailed ? "Clear Electrics" : "Fail Electrics";
        }

        // The buttons change when the next status arrives.
        private void SetFailure(string name, bool failed)
        {
            string[] cmd = { "failures", name, "mode=" + (failed ? "true" : "false") };
            simRest.RunCmdAsync(cmd);
        }

        private void Button_Fail_ASI_Click(object sender, RoutedEventArgs e)
        {
            SetFailure("airspeed", status == null || !status.ASIFailed);
        }

        private void Button_Fail_Altimeter_Click(object sender, RoutedEventArgs e)
        {
            SetFailure("altimeter", status == null || !status.AltimeterFailed);
        }

        private void Button_Fail_Pitot_Click(object sender, RoutedEventArgs e)
        {
            SetFailure("pitot", status == null || !status.PitotFailed);
        }

        private void Button_Fail_Electrical_Click(object sender, RoutedEventArgs e)
        {
            SetFailure("electrical", status == null || !status.ElectricsFailed);
        }

        #endregion

        private async void InitialiseTrafficTab()
        {
            if (!trafficTabInit)
            {
                trafficTabInit = true;
                await BuildAircraftList();
                comboTrafficSpeed.ItemsSource = trafficSpeeds;
                comboTrafficSpeed.DisplayMemberPath = "Description";
                comboTrafficSpeed.SelectedValuePath = "Speed";
                comboTrafficSpeed.SelectedIndex = 3;

                comboTrafficRange.ItemsSource = trafficRanges;
                comboTrafficRange.DisplayMemberPath = "Description";
                comboTrafficRange.SelectedValuePath = "Range";
                comboTrafficRange.SelectedIndex = 2;

                comboTrafficHeight.ItemsSource = trafficHeights;
                comboTrafficHeight.DisplayMemberPath = "Description";
                comboTrafficHeight.SelectedValuePath = "RelativeHeight";
                comboTrafficHeight.SelectedIndex = 4;

                comboTrafficRelativeHeading.ItemsSource = trafficHeadings;
                comboTrafficRelativeHeading.DisplayMemberPath = "Description";
                comboTrafficRelativeHeading.SelectedValuePath = "RelativeHeading";
                comboTrafficRelativeHeading.SelectedIndex = 18;

                comboTrafficAircraft.ItemsSource = Traffic_Aircraft;
                comboTrafficAircraft.SelectedIndex = 0;
            }
        }

        private async Task<bool> BuildAircraftList()
        {
            try
            {
                if (Traffic_Aircraft.Count == 0)
                {
                    string[] cmd = { "traffic", "aircraft" };
                    dynamic response = await simRest.QueryAsync(cmd);
                    Newtonsoft.Json.Linq.JObject jRep = response;
                    if (jRep.Count > 0)
                    {
                        string val1 = (string)jRep["status"];
                        Newtonsoft.Json.Linq.JToken jToken = jRep["aircraft"];
                        //var aircraft = jToken["title"];
                        var aircraftTypes = jToken.Children();
                        foreach (var item in aircraftTypes)
                        {
                            string type = (string)item["title"];
                            type = type.Trim();
                            Traffic_Aircraft.Add(type);
                        }
                        Traffic_Aircraft.Sort();
                    }
                }
            }
            catch (Exception ex)
            {
            }
            return (Traffic_Aircraft.Count > 0);
        }

        private async void Button_Traffic_Launch_Click(object sender, RoutedEventArgs e)
        {
            string traffic_Aircraft = (string)comboTrafficAircraft.SelectedItem;
            TrafficSpeed speed = (TrafficSpeed)comboTrafficSpeed.SelectedItem;
            TrafficRange range = (TrafficRange)comboTrafficRange.SelectedItem;
            TrafficHeight height = (TrafficHeight)comboTrafficHeight.SelectedItem;
            TrafficHeading heading = (TrafficHeading)comboTrafficRelativeHeading.SelectedItem;

            if (speed == null || traffic_Aircraft == null) return;  // not filled in until P3D is connected

            string[] cmd = { "traffic", "launch", "name=" + traffic_Aircraft,
                "range=" + range.Distance.ToString(),
                "speed=" + speed.Speed.ToString(),
                "relative_height="  + height.RelativeHeight.ToString(),
                "bearing=" + heading.RelativeHeading.ToString() };

            dynamic response = await simRest.RunCmdAsync(cmd);
        }

        private void ComboTrafficAircraft_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            //traffic_Aircraft = e.AddedItems[0].ToString();
        }

        private void Window_Closing(object sender, System.ComponentModel.CancelEventArgs e)
        {
#if (DEBUG)
#else
            MessageBoxResult result = System.Windows.MessageBox.Show("Do you really want to close the simulator?", "Warning", MessageBoxButton.YesNo);
            if (result != MessageBoxResult.Yes)
            {
                e.Cancel = true;
            }
#endif
        }

        public void ShowOSK()
        {
            {
                // Launch P3D
                ProcessStartInfo start = new ProcessStartInfo();
                // Do you want to show a console window?
                start.WindowStyle = ProcessWindowStyle.Normal;
                //start.CreateNoWindow = false;
                start.FileName = "OSK.exe";
                if (procKeyboard == null)
                {
                    procKeyboard = Process.Start(start);
                    IntPtr handle = (IntPtr)procKeyboard.Handle;
                    IntPtr hWndInsertAfter = (IntPtr)0;
                    SetWindowPos(handle, hWndInsertAfter, 0, 0, 0, 0, SetWindowPosFlags.IgnoreResize);
                }
            }
        }

        public void HideOSK()
        {
            try
            {
                if (procKeyboard != null)
                {
                    procKeyboard.Kill();
                    procKeyboard = null;
                }
            }
            catch (Exception ex)
            {
                procKeyboard = null;
            }
        }

        private void SessionPayingAccountCombo_GotKeyboardFocus(object sender, KeyboardFocusChangedEventArgs e)
        {
        }

        private void SessionPayingAccountCombo_LostKeyboardFocus(object sender, KeyboardFocusChangedEventArgs e)
        {
        }

        private void SessionPayingAccountCombo_LostFocus(object sender, RoutedEventArgs e)
        {
            HideOSK();
        }

        private void SessionPayingAccountCombo_GotFocus(object sender, RoutedEventArgs e)
        {
            ShowOSK();
        }


        private void Slider_Throttle_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            if (throttleSetting != (int)e.NewValue)
            {
                throttleSetting = (int)e.NewValue;
                simRest.CMD_Throttle_Set(throttleSetting);
            }

        }

 
        private void Button_Throttle_Min_Click(object sender, RoutedEventArgs e)
        {
            Slider_Throttle.Value = Slider_Throttle.Minimum;
        }

        private void Button_Throttle_Decrease_Click(object sender, RoutedEventArgs e)
        {
            Slider_Throttle.Value = Math.Max(Slider_Throttle.Minimum, Slider_Throttle.Value - (Slider_Throttle.Maximum - Slider_Throttle.Minimum) / 10);
        }

        private void Button_Throttle_Increase_Click(object sender, RoutedEventArgs e)
        {
            Slider_Throttle.Value = Math.Min(Slider_Throttle.Maximum, Slider_Throttle.Value + (Slider_Throttle.Maximum - Slider_Throttle.Minimum) / 10);
        }

        private void Button_Throttle_Max_Click(object sender, RoutedEventArgs e)
        {
            Slider_Throttle.Value = Slider_Throttle.Maximum;
        }
    }

    public class TextBoxOutputter : TextWriter
    {
        System.Windows.Controls.TextBox textBox = null;

        public TextBoxOutputter(System.Windows.Controls.TextBox output)
        {
            textBox = output;
        }

        public override void Write(char value)
        {
            base.Write(value);
            textBox.Dispatcher.BeginInvoke(new Action(() =>
            {
                textBox.AppendText(value.ToString());
            }));
        }

        public override Encoding Encoding
        {
            get { return System.Text.Encoding.UTF8; }
        }
    }

    public class TrafficSpeed
    {
        public int Speed { get; set; }

        public string Description { get; set; }

        public TrafficSpeed(int speed)
        {
            Speed = speed;
            Description = Speed.ToString() + " Knots";
        }
    }

    public class TrafficRange
    {
        public float Distance { get; set; }

        public string Description { get; set; }

        public TrafficRange(float distance)
        {
            Distance = distance;
            Description = distance.ToString() + " Miles";
        }
    }

    public class TrafficHeight
    {
        public int RelativeHeight { get; set; }

        public string Description { get; set; }

        public TrafficHeight(int relHeight)
        {
            RelativeHeight = relHeight;
            Description = relHeight.ToString() + " Feet";
        }
    }

    public class TrafficHeading
    {
        public int RelativeHeading { get; set; }

        public string Description { get; set; }

        public TrafficHeading(int relHeading)
        {
            RelativeHeading = relHeading;
            if (relHeading < 0)
                Description = relHeading.ToString() + " Degrees (from the left)";
            else if (relHeading == 0)
                Description = "Head on";
            else
                Description = relHeading.ToString() + " Degrees (from the right)";
        }
    }

    public class WeatherTheme
    {
        public string Name { get; set; }

        public string Description { get; set; }
        public string Title { get; set; }
        public string Text
        {
            get { return Title + " : " + Description; }
        }

        public WeatherTheme(string name, string title, string description)
        {
            Name = name;
            Title = title;
            Description = description;
        }
    }


    public class WeatherTurbulance
    {
        public string Description
        {
            get
            {
                string dsc = "";
                switch (MetarLetter)
                {
                    case "N":
                        dsc = "None";
                        break;
                    case "L":
                        dsc = "Light";
                        break;
                    case "O":
                        dsc = "Light";
                        break;
                    case "M":
                        dsc = "Moderate";
                        break;
                    case "H":
                        dsc = "Heavy";
                        break;
                    case "S":
                        dsc = "Severe";
                        break;
                }
                return dsc;
            }
        }

        public string MetarLetter { get; set; }

        public WeatherTurbulance(string metarLetter)
        {
            MetarLetter = metarLetter;
        }
    }

}

