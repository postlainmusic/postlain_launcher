package com.postlain.launcher;

import android.app.*;
import android.content.*;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.text.TextUtils;
import android.view.*;
import android.widget.*;
import androidx.media3.ui.PlayerView;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.text.DateFormat;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.function.IntConsumer;
import org.json.JSONArray;
import org.json.JSONObject;

/** Document grants are issued by the Android picker. No scanning or server upload. */
final class Studio {
    static final int PICK=851, EXPORT=852;
    private final Activity host;
    private SharedPreferences prefs;
    private AlertDialog menu;
    private final IntConsumer theme;
    private final ExecutorService executor=Executors.newSingleThreadExecutor();
    private final SharingManager sharing=new SharingManager();
    private StudioMediaPlayer mediaPlayer;
    private Dialog cinema;
    private boolean foreground;
    private boolean pendingAnalyzePick;
    private List<StudioMediaPlayer.TrackEntry> lastAudioTracks=Collections.emptyList();
    private List<StudioMediaPlayer.TrackEntry> lastTextTracks=Collections.emptyList();
    private TextView cinemaTitleView;
    private Runnable pendingOnReady;
    private boolean readyFired;

    void foreground(){foreground=true;}
    void background(){foreground=false;pause();}

    private static final String[] styles={"Eclipse","Aurora","Solar flare","Moonlight"};

    Studio(Activity host,IntConsumer theme){
        this.host=host;
        this.theme=theme;
        prefs=host.getSharedPreferences("postlain.studio",Context.MODE_PRIVATE);
    }

    void account(String id){
        close();queue.clear();current=-1;
        prefs=host.getSharedPreferences("postlain.studio."+Uri.encode(id),Context.MODE_PRIVATE);
        if(mediaPlayer!=null)mediaPlayer.usePreferences(prefs);
    }

    int palette(){return prefs.getInt("palette",0);}
    private int accent(){return PostlainThemeTokens.accentForPalette(palette());}
    private int dp(float v){return Math.round(host.getResources().getDisplayMetrics().density*v);}
    private void message(String text){Toast.makeText(host,text,Toast.LENGTH_SHORT).show();}

    private AlertDialog.Builder dialogBuilder(){
        return new AlertDialog.Builder(host,R.style.OdysseyDialog);
    }

    private AlertDialog showDark(AlertDialog.Builder builder){
        AlertDialog d=builder.show();
        int a=accent();
        for(int which:new int[]{AlertDialog.BUTTON_POSITIVE,AlertDialog.BUTTON_NEGATIVE,AlertDialog.BUTTON_NEUTRAL}){
            Button b=d.getButton(which);
            if(b!=null)b.setTextColor(which==AlertDialog.BUTTON_POSITIVE?a:PostlainThemeTokens.TEXT_SECONDARY);
        }
        return d;
    }

    private void choose(String title,String[] rows,IntConsumer action){
        ArrayAdapter<String> adapter=new ArrayAdapter<String>(host,android.R.layout.simple_list_item_1,rows){
            @Override public View getView(int position,View convertView,ViewGroup parent){
                TextView row=(TextView)super.getView(position,convertView,parent);
                row.setTextColor(PostlainThemeTokens.TEXT_PRIMARY);
                row.setTextSize(15);
                row.setPadding(dp(20),dp(14),dp(20),dp(14));
                return row;
            }
        };
        menu=showDark(dialogBuilder()
            .setTitle(title)
            .setAdapter(adapter,(d,i)->action.accept(i))
            .setNegativeButton(l("Close","Đóng"),null));
    }

    private String l(String en,String vn){
        return "vi".equals(host.getResources().getConfiguration().getLocales().get(0).getLanguage())?vn:en;
    }

    void index(Discovery panel){
        String group=l("Actions","Thao tác");
        panel.add(l("Cinema & Music","Phim và nhạc"),group,"","media video music exoplayer",this::media);
        panel.add(l("Creator Analyzer","Phân tích sáng tạo"),group,"","creator analyzer wav video audio metrics",this::pickForAnalysis);
        panel.add(l("Adaptive Sharing","Chia sẻ thích ứng"),group,"","share friend guest revoke pt-18",this::sharingMenu);
        panel.add(l("Notes","Ghi chú"),group,"","notes",this::notes);
        panel.add(l("Appearance","Giao diện"),group,"","theme palette màu sắc",this::appearance);
        for(Map.Entry<String,?> e:prefs.getAll().entrySet()){
            String key=e.getKey();
            if(!key.startsWith("note.")||!(e.getValue() instanceof String))continue;
            String content=(String)e.getValue();
            String line=content.trim().split("\n",2)[0];
            panel.add(line,l("Notes","Ghi chú"),"",content,()->edit(key));
        }
    }

    private void appearance(){
        ArrayAdapter<String> adapter=new ArrayAdapter<String>(host,android.R.layout.simple_list_item_1,styles){
            @Override public View getView(int i,View convert,ViewGroup parent){
                TextView row=(TextView)super.getView(i,convert,parent);
                int swatch=PostlainThemeTokens.accentForPalette(i);
                int px=dp(30);
                GradientDrawable chip=new GradientDrawable(
                    GradientDrawable.Orientation.TL_BR,new int[]{swatch,0xff1a243d});
                chip.setCornerRadius(px*.39f);chip.setBounds(0,0,px,px);
                row.setCompoundDrawables(chip,null,null,null);row.setCompoundDrawablePadding(px/2);
                row.setText(styles[i]+(palette()==i?"    ✓":""));
                row.setTextColor(swatch);
                row.setPadding(dp(20),dp(14),dp(20),dp(14));
                return row;
            }
        };
        menu=showDark(dialogBuilder().setTitle(l("Appearance","Giao diện")).setAdapter(adapter,(d,n)->{
            theme.accept(n);prefs.edit().putInt("palette",n).apply();
        }).setNegativeButton(l("Close","Đóng"),null));
    }

    void show(){
        choose("POSTLAIN   /   Studio",new String[]{
            l("Cinema & Music","Phim và nhạc"),
            l("Creator Analyzer (WAV/Video)","Phân tích WAV / Video"),
            l("Adaptive Sharing (PT-18)","Chia sẻ thích ứng (PT-18)"),
            l("Notes","Ghi chú"),
            l("Appearance","Giao diện")+"   ·   "+styles[palette()]
        },i->{
            if(i==0)media();
            if(i==1)pickForAnalysis();
            if(i==2)sharingMenu();
            if(i==3)notes();
            if(i==4)appearance();
        });
    }

    private final ArrayList<Uri> queue=new ArrayList<>();
    private int current=-1;

    private void saveQueue(){
        JSONArray data=new JSONArray();
        for(Uri uri:queue)data.put(uri.toString());
        prefs.edit().putString("queue",data.toString()).apply();
    }

    private void loadQueue(){
        queue.clear();current=-1;
        try{
            JSONArray data=new JSONArray(prefs.getString("queue","[]"));
            for(int i=0;i<data.length()&&i<64;i++){
                Uri uri=Uri.parse(data.getString(i));if("content".equals(uri.getScheme()))queue.add(uri);
            }
        }catch(Exception ignored){}
    }

    void playlist(Intent result){
        ClipData clip=result.getClipData();
        ArrayList<Uri> selection=new ArrayList<>();
        int count=clip==null?1:clip.getItemCount();
        for(int i=0;i<count&&i<64;i++){
            Uri u=clip==null?result.getData():clip.getItemAt(i).getUri();
            if(u==null||!"content".equals(u.getScheme())||selection.contains(u))continue;
            try{host.getContentResolver().takePersistableUriPermission(u,Intent.FLAG_GRANT_READ_URI_PERMISSION);}
            catch(SecurityException ignored){}
            selection.add(u);
        }
        if(selection.isEmpty())return;
        queue.clear();queue.addAll(selection);saveQueue();playAt(0);
        if(count>64)message(l("Using first 64 files","Đã lấy 64 tệp đầu tiên"));
    }

    private String title(Uri uri){
        if(uri==null)return l("Media","Đa phương tiện");
        String name=uri.getLastPathSegment();
        if(name==null)return l("Media","Đa phương tiện");
        return name.substring(name.lastIndexOf('/')+1);
    }

    private void playAt(int index){
        if(index<0||index>=queue.size())return;
        current=index;start(queue.get(index),()->{},true);
    }

    private void viewQueue(){
        String[] names=new String[queue.size()];
        for(int i=0;i<names.length;i++)names[i]=(i+1)+"    "+title(queue.get(i));
        choose(l("Play queue","Danh sách phát"),names,this::playAt);
    }

    private void pick(boolean share){
        pendingAnalyzePick=false;
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
            .setType("*/*").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        if(!share)intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true).putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"video/*","audio/*"});
        try{host.startActivityForResult(intent,share?PICK+2:PICK);}
        catch(RuntimeException e){message("No document picker available");}
    }

    private void pickForAnalysis(){
        pendingAnalyzePick=true;
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
            .setType("*/*")
            .putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"audio/*","video/*"})
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try{host.startActivityForResult(intent,PICK+2);}
        catch(RuntimeException e){pendingAnalyzePick=false;message("No document picker available");}
    }

    void result(int request,Uri uri){
        if(uri==null||!"content".equals(uri.getScheme()))return;
        try{
            if(request==EXPORT){
                String text=prefs.getString("export","");
                try(OutputStream out=host.getContentResolver().openOutputStream(uri,"wt")){
                    if(out==null)throw new IOException();
                    out.write(text.getBytes(StandardCharsets.UTF_8));
                }
                prefs.edit().remove("export").apply();
                message(l("Saved","Đã lưu"));return;
            }
            if(request==PICK+2){
                if(pendingAnalyzePick){
                    pendingAnalyzePick=false;
                    analyze(uri);
                    return;
                }
                String type=host.getContentResolver().getType(uri);
                SharingManager.shareUriViaChooser(host,"Share a copy",uri,type==null?"application/octet-stream":type);
                return;
            }
            if(request==PICK){
                try{host.getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);}
                catch(SecurityException ignored){}
                play(uri,()->{});
            }
        }catch(IOException|RuntimeException e){message(l("File access unavailable","Không thể truy cập tệp"));}
    }

    void share(String text){
        try{SharingManager.shareTextViaChooser(host,"Share",text);}
        catch(RuntimeException e){message("No compatible app");}
    }

    private void analyze(Uri uri){
        message(l("Analyzing media…","Đang phân tích tệp…"));
        executor.execute(()->{
            try{
                JSONObject report=CreatorAnalyzer.analyzeUri(host.getApplicationContext(),uri);
                String formatted=formatCreatorReport(title(uri),report);
                String rawJson=report.toString(2);
                host.runOnUiThread(()->{
                    if(host.isFinishing()||host.isDestroyed())return;
                    showCreatorReportDialog(title(uri),formatted,rawJson);
                });
            }catch(Exception e){
                String err=e.getMessage()==null?l("Analysis failed","Phân tích thất bại"):e.getMessage();
                host.runOnUiThread(()->{
                    if(host.isFinishing()||host.isDestroyed())return;
                    showDark(dialogBuilder()
                        .setTitle(l("Creator Analyzer","Phân tích sáng tạo"))
                        .setMessage(err)
                        .setNegativeButton(l("Close","Đóng"),null));
                });
            }
        });
    }

    private String formatCreatorReport(String name,JSONObject r){
        StringBuilder sb=new StringBuilder();
        sb.append(name).append("\n");
        sb.append("Non-destructive · SAF read-only\n\n");
        String mime=r.optString("mimeType","");
        if(!mime.isEmpty())sb.append("MIME: ").append(mime).append("\n");
        long durMs=r.optLong("durationMs",0L);
        if(durMs>0)sb.append("Duration: ").append(formatDuration(durMs)).append("\n");
        long bps=r.optLong("bitrateBps",0L);
        if(bps>0)sb.append("Bitrate: ").append(bps/1000L).append(" kbps\n");
        int w=r.optInt("width",0),h=r.optInt("height",0);
        if(w>0&&h>0){
            sb.append("Video: ").append(w).append("×").append(h);
            int fps=r.optInt("videoFps",0);
            if(fps>0)sb.append(" · ").append(fps).append(" fps");
            int rot=r.optInt("rotationDeg",0);
            if(rot!=0)sb.append(" · rot ").append(rot).append("°");
            sb.append("\n");
        }
        String vCodec=r.optString("videoCodec","");
        if(!vCodec.isEmpty())sb.append("Video Codec: ").append(vCodec).append("\n");
        String aCodec=r.optString("audioCodec","");
        if(!aCodec.isEmpty())sb.append("Audio Codec: ").append(aCodec).append("\n");
        int sr=r.optInt("audioSampleRateHz",0);
        int ch=r.optInt("audioChannels",0);
        if(sr>0||ch>0)sb.append("Audio: ").append(sr>0?(sr+" Hz"):"").append(sr>0&&ch>0?" · ":"").append(ch>0?(ch+" ch"):"").append("\n");

        JSONObject wav=r.optJSONObject("wavAnalysis");
        if(wav!=null){
            sb.append("\n— Native WAV Signal Metrics —\n");
            if(wav.has("error")){
                sb.append("Status: ").append(wav.optString("error")).append("\n");
            }else{
                sb.append("Rate: ").append(wav.optInt("rateHz")).append(" Hz · ")
                  .append(wav.optInt("bits")).append("-bit · ")
                  .append(wav.optInt("channels")).append(" ch\n");
                sb.append("Frames: ").append(wav.optLong("frames")).append("\n");
                if(wav.optBoolean("stereoMeasured",false)){
                    sb.append(String.format(Locale.US,"Stereo Correlation: %.4f\n",wav.optDouble("correlation",0.0)));
                }
                JSONArray stats=wav.optJSONArray("channelStats");
                if(stats!=null){
                    for(int i=0;i<stats.length();i++){
                        JSONObject c=stats.optJSONObject(i);
                        if(c==null)continue;
                        sb.append(String.format(Locale.US,
                            "Ch %d: peak %.4f · rms %.4f · dc %.4f · rails %d · clipRun %d\n",
                            i+1,c.optDouble("peak",0),c.optDouble("rms",0),
                            c.optDouble("dc",0),c.optLong("rails",0),c.optLong("longestClipRun",0)));
                    }
                }
            }
        }
        return sb.toString().trim();
    }

    private String formatDuration(long ms){
        long totalSec=ms/1000L;
        long h=totalSec/3600L;
        long m=(totalSec%3600L)/60L;
        long s=totalSec%60L;
        return h>0
            ?String.format(Locale.US,"%d:%02d:%02d",h,m,s)
            :String.format(Locale.US,"%d:%02d",m,s);
    }

    private void showCreatorReportDialog(String name,String summary,String rawJson){
        ScrollView scroll=new ScrollView(host);
        LinearLayout box=new LinearLayout(host);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(20),dp(16),dp(20),dp(16));
        box.setBackgroundColor(PostlainThemeTokens.SURFACE_BASE);

        TextView badge=new TextView(host);
        badge.setText("CREATOR INTELLIGENCE · PT-19");
        badge.setTextColor(accent());
        badge.setTextSize(11);
        badge.setTypeface(Typeface.DEFAULT_BOLD);
        badge.setLetterSpacing(0.12f);
        box.addView(badge);

        TextView body=new TextView(host);
        body.setText(summary);
        body.setTextColor(PostlainThemeTokens.TEXT_PRIMARY);
        body.setTextSize(13.5f);
        body.setTypeface(Typeface.MONOSPACE);
        body.setPadding(0,dp(12),0,dp(4));
        box.addView(body);

        scroll.addView(box);
        menu=showDark(dialogBuilder()
            .setTitle(l("Creator Report · ","Báo cáo phân tích · ")+name)
            .setView(scroll)
            .setPositiveButton(l("Share report","Chia sẻ báo cáo"),(d,w)->share("POSTLAIN Creator Report\n\n"+summary+"\n\n"+rawJson))
            .setNegativeButton(l("Close","Đóng"),null));
    }

    private void sharingMenu(){
        List<SharingManager.ShareRecord> active=sharing.activeRecords();
        ArrayList<String> rows=new ArrayList<>();
        ArrayList<Runnable> actions=new ArrayList<>();

        rows.add(l("＋   Create Friend Share (24h)","＋   Tạo chia sẻ bạn bè (24h)"));
        actions.add(()->createShare(SharingManager.Audience.FRIEND,24L*3600L));

        rows.add(l("＋   Create Guest Share (1h)","＋   Tạo chia sẻ khách (1h)"));
        actions.add(()->createShare(SharingManager.Audience.GUEST,3600L));

        rows.add(l("Active Shares","Chia sẻ đang hoạt động")+"   ·   "+active.size());
        actions.add(this::listActiveShares);

        rows.add(l("Share a local file","Chia sẻ tệp cục bộ"));
        actions.add(()->pick(true));

        choose(l("Adaptive Sharing · PT-18","Chia sẻ thích ứng · PT-18"),rows.toArray(new String[0]),i->actions.get(i).run());
    }

    private void createShare(SharingManager.Audience audience,long ttlSec){
        SharingManager.ShareRecord rec=sharing.createLocalDraft(audience,"studio_item",ttlSec);
        String exp=DateFormat.getDateTimeInstance(DateFormat.SHORT,DateFormat.SHORT).format(new Date(rec.expiresAtEpochSec*1000L));
        String info=l("Share ID: ","Mã chia sẻ: ")+rec.shareId
            +"\n"+l("Audience: ","Đối tượng: ")+rec.audience.wire
            +"\n"+l("Expires: ","Hết hạn: ")+exp
            +"\n\n"+l("Local draft ready. Revoke anytime from Active Shares.","Bản nháp đã tạo. Có thể thu hồi bất kỳ lúc nào.");
        menu=showDark(dialogBuilder()
            .setTitle(l("Adaptive Share Created","Đã tạo chia sẻ thích ứng"))
            .setMessage(info)
            .setPositiveButton(l("Share","Chia sẻ"),(d,w)->share("POSTLAIN Share ("+rec.audience.wire+"): "+rec.shareId+" (expires "+exp+")"))
            .setNeutralButton(l("Revoke","Thu hồi"),(d,w)->{
                sharing.revokeLocal(rec.shareId);
                message(l("Share revoked","Đã thu hồi chia sẻ"));
            })
            .setNegativeButton(l("Close","Đóng"),null));
    }

    private void listActiveShares(){
        List<SharingManager.ShareRecord> active=sharing.activeRecords();
        if(active.isEmpty()){
            message(l("No active shares","Không có chia sẻ nào đang hoạt động"));
            return;
        }
        String[] labels=new String[active.size()];
        DateFormat df=DateFormat.getDateTimeInstance(DateFormat.SHORT,DateFormat.SHORT);
        for(int i=0;i<active.size();i++){
            SharingManager.ShareRecord r=active.get(i);
            labels[i]=r.audience.wire.toUpperCase(Locale.US)+" · "+r.shareId+" · "+df.format(new Date(r.expiresAtEpochSec*1000L));
        }
        choose(l("Active Shares","Chia sẻ đang hoạt động"),labels,i->{
            SharingManager.ShareRecord r=active.get(i);
            choose(r.shareId,new String[]{l("Share code","Chia sẻ mã"),l("Revoke share","Thu hồi chia sẻ")},j->{
                if(j==0)share("POSTLAIN Share ("+r.audience.wire+"): "+r.shareId);
                if(j==1){
                    sharing.revokeLocal(r.shareId);
                    message(l("Revoked "+r.shareId,"Đã thu hồi "+r.shareId));
                    listActiveShares();
                }
            });
        });
    }

    private void media(){
        loadQueue();
        String last=prefs.getString("media","");
        if(last.isEmpty()&&queue.isEmpty()){pick(false);return;}
        ArrayList<String> names=new ArrayList<>();
        ArrayList<Runnable> actions=new ArrayList<>();
        if(!last.isEmpty()){
            Uri previous=Uri.parse(last);
            names.add(l("Resume","Phát tiếp")+"   ·   "+title(previous));
            actions.add(()->{int pos=queue.indexOf(previous);if(pos>=0)playAt(pos);else play(previous,()->{});});
        }
        names.add(l("Choose files","Chọn tệp mới"));actions.add(()->pick(false));
        if(!queue.isEmpty()){
            names.add(l("Play queue","Danh sách phát")+"   ·   "+queue.size());actions.add(this::viewQueue);
            names.add(l("Shuffle","Phát ngẫu nhiên"));actions.add(()->{Collections.shuffle(queue);saveQueue();playAt(0);});
        }
        names.add(l("Clear session","Xóa phiên phát"));actions.add(()->{
            if(mediaPlayer!=null)mediaPlayer.clearSavedPositions();
            SharedPreferences.Editor edit=prefs.edit().remove("media").remove("queue");
            for(String key:prefs.getAll().keySet())if(key.startsWith("time:"))edit.remove(key);
            edit.apply();queue.clear();current=-1;
        });
        choose(l("Cinema & Music","Phim và nhạc"),names.toArray(new String[0]),i->actions.get(i).run());
    }

    void pause(){
        if(mediaPlayer!=null)mediaPlayer.pause();
    }

    void close(){
        if(menu!=null){menu.dismiss();menu=null;}
        if(cinema!=null){
            pause();
            Dialog d=cinema;
            cinema=null;
            d.dismiss();
        }
        if(mediaPlayer!=null){
            mediaPlayer.release();
            mediaPlayer=null;
        }
    }

    private void ensurePlayer(){
        if(mediaPlayer!=null)return;
        mediaPlayer=new StudioMediaPlayer(host,new StudioMediaPlayer.Listener(){
            @Override public void onStateChanged(boolean playing,long positionMs,long durationMs){
                host.runOnUiThread(()->{
                    if(playing&&!readyFired&&pendingOnReady!=null){
                        readyFired=true;
                        pendingOnReady.run();
                    }
                    if(cinemaTitleView!=null&&mediaPlayer!=null){
                        Uri u=mediaPlayer.currentUri();
                        if(u!=null){
                            int idx=mediaPlayer.currentMediaItemIndex();
                            String label=queue.size()>1&&idx>=0
                                ?(idx+1)+" · "+queue.size()
                                :"MEDIA";
                            cinemaTitleView.setText("POSTLAIN  /  "+label+"  —  "+title(u));
                        }
                    }
                });
            }
            @Override public void onError(String err){
                host.runOnUiThread(()->{
                    Uri failedUri=mediaPlayer!=null?mediaPlayer.currentUri():null;
                    if(cinema!=null){Dialog d=cinema;cinema=null;d.dismiss();}
                    choose(l("Cannot play this format","Không phát được định dạng này"),
                        new String[]{l("Open in another player","Mở bằng trình phát khác"),l("Choose another file","Chọn tệp khác")},i->{
                            if(i==1){pick(false);return;}
                            if(failedUri==null)return;
                            try{host.startActivity(new Intent(Intent.ACTION_VIEW,failedUri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION));}
                            catch(RuntimeException e){message("No compatible player");}
                        });
                });
            }
            @Override public void onTracksChanged(List<StudioMediaPlayer.TrackEntry> audioTracks,List<StudioMediaPlayer.TrackEntry> textTracks){
                lastAudioTracks=audioTracks;
                lastTextTracks=textTracks;
            }
        });
        mediaPlayer.usePreferences(prefs);
    }

    private Button consolePill(String label){
        Button b=new Button(host);
        b.setText(label);
        b.setAllCaps(false);
        b.setTextColor(PostlainThemeTokens.TEXT_PRIMARY);
        b.setTextSize(12);
        GradientDrawable bg=new GradientDrawable();
        bg.setColor(PostlainThemeTokens.SURFACE_ELEVATED);
        bg.setCornerRadius(dp(18));
        bg.setStroke(dp(1),0x55B8C7FF);
        b.setBackground(bg);
        b.setPadding(dp(14),dp(6),dp(14),dp(6));
        return b;
    }

    private void showTrackSelector(){
        ArrayList<String> labels=new ArrayList<>();
        ArrayList<StudioMediaPlayer.TrackEntry> entries=new ArrayList<>();
        for(StudioMediaPlayer.TrackEntry e:lastAudioTracks){
            labels.add(l("Audio","Âm thanh")+" · "+e.label+(e.selected?"  ✓":""));
            entries.add(e);
        }
        for(StudioMediaPlayer.TrackEntry e:lastTextTracks){
            labels.add(l("Subtitle","Phụ đề")+" · "+e.label+(e.selected?"  ✓":""));
            entries.add(e);
        }
        if(entries.isEmpty()){
            message(l("No alternate audio or subtitle tracks","Không có track âm thanh/phụ đề khác"));
            return;
        }
        choose(l("Audio & Subtitles","Âm thanh & Phụ đề"),labels.toArray(new String[0]),i->{
            if(mediaPlayer==null)return;
            StudioMediaPlayer.TrackEntry t=entries.get(i);
            mediaPlayer.selectTrack(t.groupIndex,t.trackIndex);
        });
    }

    void play(Uri uri,Runnable onReady){current=-1;start(uri,onReady,false);}

    private void start(Uri uri,Runnable onReady,boolean useQueue){
        close();
        pendingOnReady=onReady;
        readyFired=false;
        lastAudioTracks=Collections.emptyList();
        lastTextTracks=Collections.emptyList();

        Dialog dialog=new Dialog(host,android.R.style.Theme_Material_NoActionBar_Fullscreen);
        cinema=dialog;

        FrameLayout root=new FrameLayout(host);
        root.setBackgroundColor(PostlainThemeTokens.DEEP_BLACK);

        PlayerView playerView=new PlayerView(host);
        playerView.setUseController(true);
        playerView.setShowBuffering(PlayerView.SHOW_BUFFERING_WHEN_PLAYING);
        playerView.setBackgroundColor(PostlainThemeTokens.DEEP_BLACK);
        root.addView(playerView,new FrameLayout.LayoutParams(-1,-1,Gravity.CENTER));

        LinearLayout topBar=new LinearLayout(host);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setGravity(Gravity.CENTER_VERTICAL);
        topBar.setPadding(dp(18),dp(14),dp(18),dp(10));
        topBar.setBackground(new GradientDrawable(
            GradientDrawable.Orientation.TOP_BOTTOM,new int[]{0xCC050509,0x00050509}));

        TextView titleView=new TextView(host);
        cinemaTitleView=titleView;
        String mode=useQueue&&queue.size()>1?(current+1)+" · "+queue.size():"MEDIA";
        titleView.setText("POSTLAIN  /  "+mode+"  —  "+title(uri));
        titleView.setTextColor(PostlainThemeTokens.TEXT_PRIMARY);
        titleView.setTextSize(14);
        titleView.setSingleLine(true);
        titleView.setEllipsize(TextUtils.TruncateAt.END);
        LinearLayout.LayoutParams tlp=new LinearLayout.LayoutParams(0,-2,1f);
        tlp.setMarginEnd(dp(12));
        topBar.addView(titleView,tlp);

        Button tracksBtn=consolePill(l("Tracks","Track"));
        LinearLayout.LayoutParams blp=new LinearLayout.LayoutParams(-2,-2);
        blp.setMarginEnd(dp(8));
        tracksBtn.setOnClickListener(v->showTrackSelector());
        topBar.addView(tracksBtn,blp);

        Button exitBtn=consolePill(l("Close","Đóng"));
        exitBtn.setOnClickListener(v->dialog.dismiss());
        topBar.addView(exitBtn,new LinearLayout.LayoutParams(-2,-2));

        root.addView(topBar,new FrameLayout.LayoutParams(-1,-2,Gravity.TOP));
        dialog.setContentView(root);

        ensurePlayer();
        mediaPlayer.attachView(playerView);
        prefs.edit().putString("media",uri.toString()).apply();

        dialog.setOnDismissListener(d->{
            cinemaTitleView=null;
            if(cinema==dialog){cinema=null;}
            if(mediaPlayer!=null){mediaPlayer.pause();mediaPlayer.savePosition();}
        });

        dialog.show();
        if(useQueue&&!queue.isEmpty()&&current>=0){
            mediaPlayer.setQueue(queue,current);
        }else{
            mediaPlayer.playUri(uri,null);
        }
        if(!foreground||host.isFinishing()||host.isDestroyed()){
            mediaPlayer.pause();
        }
    }

    private void notes(){
        ArrayList<String> keys=new ArrayList<>();
        for(String k:prefs.getAll().keySet())if(k.startsWith("note."))keys.add(k);
        keys.sort(Collections.reverseOrder());
        ArrayList<String> names=new ArrayList<>();
        names.add(l("＋   New note","＋   Ghi chú mới"));
        for(String k:keys){
            String line=prefs.getString(k,"").trim().split("\\n",2)[0];
            names.add(line.isEmpty()?"Untitled":line.substring(0,Math.min(50,line.length())));
        }
        choose(l("Notes   ·   on this device","Ghi chú   ·   trên máy"),names.toArray(new String[0]),i->{
            if(i==0&&keys.size()>=100){message("100 notes saved. Export or remove a note first.");return;}
            edit(i==0?"note."+System.currentTimeMillis():keys.get(i-1));
        });
    }

    private void edit(String key){
        EditText input=new EditText(host);
        input.setHint(l("Write a note","Viết ghi chú"));input.setMinLines(3);input.setMaxLines(10);
        input.setGravity(Gravity.TOP);input.setText(prefs.getString(key,""));
        input.setTextColor(PostlainThemeTokens.TEXT_PRIMARY);
        input.setHintTextColor(PostlainThemeTokens.TEXT_SECONDARY);
        input.setPadding(dp(20),dp(16),dp(20),dp(16));
        input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(16000)});
        AlertDialog d=showDark(dialogBuilder().setTitle(l("Notes","Ghi chú")).setView(input)
            .setPositiveButton(l("Save","Lưu"),(q,i)->{
                String value=input.getText().toString();
                if(!value.trim().isEmpty())prefs.edit().putString(key,value).apply();
                notes();
            }).setNegativeButton(l("Cancel","Hủy"),null).setNeutralButton(l("More","Thêm"),null));
        d.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(v->choose(l("Note actions","Tác vụ"),
            new String[]{l("Share text","Chia sẻ"),l("Export .txt","Xuất .txt"),l("Delete","Xóa")},i->{
                String text=input.getText().toString();
                if(i==0)share(text);
                if(i==1){
                    prefs.edit().putString("export",text).apply();
                    try{host.startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT)
                        .addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain").putExtra(Intent.EXTRA_TITLE,"POSTLAIN.txt"),EXPORT);}
                    catch(RuntimeException e){message("No document provider");}
                }
                if(i==2)showDark(dialogBuilder().setMessage(l("Delete this note?","Xóa ghi chú này?"))
                    .setNegativeButton(l("Cancel","Hủy"),null).setPositiveButton(l("Delete","Xóa"),(q,w)->{
                        prefs.edit().remove(key).apply();d.dismiss();notes();
                    }));
            }));
    }
}
