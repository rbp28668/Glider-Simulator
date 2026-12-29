using System;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;

namespace CGC_Sim_IOS
{
    /// <summary>
    /// Controls the winch for the ASK21 that has its own flight model (ASK21_Winch.dll).
    /// Goes through P3DControl, which checks each command and says why if it can't be done.
    /// </summary>
    public partial class WinchPanel : UserControl
    {
        private const int POWER_STEP = 10;  // percent

        private SimRestConnection simRest = null;
        private WinchStatus status = null;  // null if P3DControl can't be reached
        private bool refreshing = false;

        // The status takes a moment to catch up with a change of power, so until it has
        // use what was asked for. Otherwise a quick second press would be lost.
        private int requestedPower = 0;
        private DateTime requestedPowerUntil = DateTime.MinValue;

        public WinchPanel()
        {
            InitializeComponent();
        }

        internal void Init(SimRestConnection simRest)
        {
            this.simRest = simRest;
        }

        private int Power
        {
            get { return DateTime.UtcNow < requestedPowerUntil ? requestedPower : status.Power; }
        }

        // Call regularly while the panel is showing.
        internal async Task Refresh()
        {
            if (simRest == null || refreshing) return;
            refreshing = true;
            try
            {
                status = await simRest.CMD_Winch_Status();
                Show();
            }
            finally
            {
                refreshing = false;
            }
        }

        private void Show()
        {
            bool available = status != null && status.Available;
            bool launching = available && status.IsLaunching;

            if (status == null) Text_Stage.Text = "No reply from P3DControl";
            else if (!available) Text_Stage.Text = "The winch glider isn't running";
            else if (launching) Text_Stage.Text = status.StageName;
            else Text_Stage.Text = status.Ready ? "Ready to launch" : "Not launching";

            Text_Power.Text = available ? Power + "%" : "-";
            Text_Throttle.Text = available ? status.Throttle + "%" : "-";
            Text_Tension.Text = available ? (status.Tension / 1000.0).ToString("0.0") + " kN" : "-";

            Button_Launch.IsEnabled = available && !launching && status.Ready;
            Button_Release.IsEnabled = launching;
            Button_Power_Down.IsEnabled = available && Power > 0;
            Button_Power_Up.IsEnabled = available && Power < 100;
            Button_Fade.IsEnabled = launching && status.HasPower;
            Button_Drop_Left.IsEnabled = launching;
            Button_Drop_Right.IsEnabled = launching;
        }

        private async Task<bool> Send(string command, string parameter = null)
        {
            string problem = await simRest.CMD_Winch(command, parameter);
            Text_Message.Text = problem ?? "";
            return problem == null;
        }

        private async Task ChangePower(int change)
        {
            if (status == null) return;
            int power = Math.Max(0, Math.Min(100, Power + change));
            requestedPower = power;
            requestedPowerUntil = DateTime.UtcNow.AddSeconds(1);
            if (!await Send("power", "value=" + power))
            {
                requestedPowerUntil = DateTime.MinValue;
            }
        }

        private async void Button_Launch_Click(object sender, RoutedEventArgs e)
        {
            if (await Send("launch"))
            {
                simRest.CMD_Position_Clear_History();
            }
        }

        private async void Button_Release_Click(object sender, RoutedEventArgs e)
        {
            await Send("release");
        }

        private async void Button_Power_Down_Click(object sender, RoutedEventArgs e)
        {
            await ChangePower(-POWER_STEP);
        }

        private async void Button_Power_Up_Click(object sender, RoutedEventArgs e)
        {
            await ChangePower(POWER_STEP);
        }

        private async void Button_Fade_Click(object sender, RoutedEventArgs e)
        {
            await Send("fade");
        }

        private async void Button_Drop_Left_Click(object sender, RoutedEventArgs e)
        {
            await Send("wing_drop", "side=left");
        }

        private async void Button_Drop_Right_Click(object sender, RoutedEventArgs e)
        {
            await Send("wing_drop", "side=right");
        }
    }
}
