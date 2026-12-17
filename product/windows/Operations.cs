// Local-only POSTLAIN ALL read client. The ledger and authorization stay on the server.
using System;
using System.Drawing;
using System.Windows.Forms;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Web.Script.Serialization;
using System.Collections.Generic;

class Operations : Form {
    TextBox port = new TextBox { Width=80, MaxLength=5 };
    TextBox key = new TextBox { Width=355, MaxLength=64, UseSystemPasswordChar=true };
    Button refresh = new Button {Text="Connect",AutoSize=true};
    Label status = new Label { Text="Use the local session from sandbox/server.mjs", Dock=DockStyle.Bottom, Height=50 };
    ListView table = new ListView { Dock=DockStyle.Fill, View=View.Details, FullRowSelect=true };
    HttpClient client = new HttpClient(new HttpClientHandler {AllowAutoRedirect=false,UseProxy=false,UseCookies=false}){
        Timeout=TimeSpan.FromSeconds(5),MaxResponseContentBufferSize=1024*1024
    };
    public Operations() {
        Text="POSTLAIN ALL   /   Local simulation";
        Size=new Size(940,600);
        Font=new Font("Segoe UI",11);
        BackColor=Color.FromArgb(11,17,35);
        ForeColor=Color.White;
        Padding=new Padding(25);
        FlowLayoutPanel bar=new FlowLayoutPanel{Dock=DockStyle.Top,AutoSize=true};
        bar.Controls.AddRange(new Control[]{new Label{Text="Port",AutoSize=true},port,new Label{Text="Key",AutoSize=true},key,refresh});
        refresh.BackColor=Color.FromArgb(36,67,117);
        table.BackColor=BackColor;table.ForeColor=ForeColor;
        foreach(string col in new string[]{"Test account","Plan","Renewal","Lifetime","Buyout (PC)","Rewards (PC)"})table.Columns.Add(col,135);
        Controls.Add(table);Controls.Add(bar);Controls.Add(status);
        refresh.Click+=async delegate{
            int p;
            table.Items.Clear();
            if(!int.TryParse(port.Text,out p)||p<1||p>65535||!System.Text.RegularExpressions.Regex.IsMatch(key.Text,"^[a-f0-9]{64}$")){
                status.Text="Enter the port and session key shown in the local terminal.";return;
            }
            refresh.Enabled=false;
            try{
                using(var req=new HttpRequestMessage(HttpMethod.Get,"http://127.0.0.1:"+p+"/v1/report")){
                    req.Headers.Authorization=new AuthenticationHeaderValue("Bearer",key.Text);
                    using(var res=await client.SendAsync(req)){
                        res.EnsureSuccessStatusCode();
                        string body=await res.Content.ReadAsStringAsync();
                        var report=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(body);
                        if(!Convert.ToBoolean(report["sandbox"]))throw new Exception();
                        foreach(Dictionary<string,object> a in (System.Collections.IEnumerable)report["accounts"]){
                            table.Items.Add(new ListViewItem(new string[]{(string)a["id"],(string)a["tier"],
                                a["renewing"].ToString(),(Convert.ToDouble(a["progress"])/Convert.ToDouble(a["unit"])).ToString("P2"),
                                (Convert.ToDecimal(a["buyout"])/100).ToString("F2"),(Convert.ToDecimal(a["rewards"])/100).ToString("F2")}));
                        }
                        status.Text="Local simulation   /   "+report["count"]+" events   /   Android "+report["release"];
                        refresh.Text="Refresh";
                    }
                }
            }catch(Exception){table.Items.Clear();status.Text="Session unavailable. Check the local server and session key.";}
            finally{refresh.Enabled=true;}
        };
        FormClosed+=delegate{client.Dispose();};
    }
    [STAThread] static void Main(){Application.EnableVisualStyles();Application.Run(new Operations());}
}
