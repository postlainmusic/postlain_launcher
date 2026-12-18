package com.postlain.launcher;

import android.app.*;
import android.content.*;
import android.graphics.Color;
import android.net.Uri;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.function.IntConsumer;

/** Document grants are issued by the Android picker. No scanning or server upload. */
final class Studio {
    static final int PICK=851, EXPORT=852;
    private final Activity host;
    private SharedPreferences prefs;
    private AlertDialog menu;
    private final IntConsumer theme;
    private VideoView player;
    private Dialog cinema;
    private String positionKey;
    private boolean prepared,foreground;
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
    }
    int palette(){return prefs.getInt("palette",0);}
    private void message(String text){Toast.makeText(host,text,Toast.LENGTH_SHORT).show();}
    private void choose(String title,String[] rows,IntConsumer action){
        menu=new AlertDialog.Builder(host)
            .setTitle(title).setItems(rows,(d,i)->action.accept(i)).setNegativeButton(l("Close","Đóng"),null).show();
    }
    private String l(String en,String vn){return "vi".equals(host.getResources().getConfiguration().getLocales().get(0).getLanguage())?vn:en;}
    void index(Discovery panel){
        String group=l("Actions","Thao tác");
        panel.add(l("Cinema & Music","Phim và nhạc"),group,"","media video music",this::media);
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
        int[] swatches={0xffb8c7ff,0xff89f3dc,0xffffc191,0xffeef2ff};
        ArrayAdapter<String> adapter=new ArrayAdapter<String>(host,android.R.layout.simple_list_item_1,styles){
            @Override public View getView(int i,View convert,ViewGroup parent){
                TextView row=(TextView)super.getView(i,convert,parent);
                int px=Math.round(host.getResources().getDisplayMetrics().density*30);
                android.graphics.drawable.GradientDrawable chip=new android.graphics.drawable.GradientDrawable(
                    android.graphics.drawable.GradientDrawable.Orientation.TL_BR,new int[]{swatches[i],0xff1a243d});
                chip.setCornerRadius(px*.39f);chip.setBounds(0,0,px,px);
                row.setCompoundDrawables(chip,null,null,null);row.setCompoundDrawablePadding(px/2);
                row.setText(styles[i]+(palette()==i?"    ✓":""));row.setTextColor(swatches[i]);return row;
            }
        };
        menu=new AlertDialog.Builder(host).setTitle(l("Appearance","Giao diện")).setAdapter(adapter,(d,n)->{
            theme.accept(n);prefs.edit().putInt("palette",n).apply();
        }).setNegativeButton(l("Close","Đóng"),null).show();
    }
    void show(){
        choose("POSTLAIN   /   Studio",new String[]{l("Cinema & Music","Phim và nhạc"),l("Notes","Ghi chú"),
            l("Appearance","Giao diện")+"   ·   "+styles[palette()],l("Share a file","Chia sẻ tệp")},i->{
            if(i==0)media();
            if(i==1)notes();
            if(i==2)appearance();
            if(i==3)pick(true);
        });
    }
    private final ArrayList<Uri> queue=new ArrayList<>();
    private int current=-1;
    private void saveQueue(){
        org.json.JSONArray data=new org.json.JSONArray();
        for(Uri uri:queue)data.put(uri.toString());
        prefs.edit().putString("queue",data.toString()).apply();
    }
    private void loadQueue(){
        queue.clear();current=-1;
        try{
            org.json.JSONArray data=new org.json.JSONArray(prefs.getString("queue","[]"));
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
        String name=uri.getLastPathSegment();
        if(name==null)return l("Media","Đa phương tiện");
        return name.substring(name.lastIndexOf('/')+1);
    }
    private void playAt(int index){
        if(index<0||index>=queue.size())return;
        current=index;start(queue.get(index),()->{});
    }
    private void viewQueue(){
        String[] names=new String[queue.size()];
        for(int i=0;i<names.length;i++)names[i]=(i+1)+"    "+title(queue.get(i));
        choose(l("Play queue","Danh sách phát"),names,this::playAt);
    }
    private void pick(boolean share){
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
            .setType("*/*").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        if(!share)intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true).putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"video/*","audio/*"});
        try{host.startActivityForResult(intent,share?PICK+2:PICK);}
        catch(RuntimeException e){message("No document picker available");}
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
                String type=host.getContentResolver().getType(uri);
                Intent send=new Intent(Intent.ACTION_SEND).setType(type==null?"application/octet-stream":type)
                    .putExtra(Intent.EXTRA_STREAM,uri)
                    .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                send.setClipData(ClipData.newRawUri("File",uri));
                host.startActivity(Intent.createChooser(send,"Share a copy"));return;
            }
            if(request==PICK){
                try{host.getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);}
                catch(SecurityException ignored){}
                play(uri,()->{});
            }
        }catch(IOException|RuntimeException e){message(l("File access unavailable","Không thể truy cập tệp"));}
    }
    void share(String text){
        try{host.startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND)
            .setType("text/plain").putExtra(Intent.EXTRA_TEXT,text),"Share"));}
        catch(RuntimeException e){message("No compatible app");}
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
            SharedPreferences.Editor edit=prefs.edit().remove("media").remove("queue");
            for(String key:prefs.getAll().keySet())if(key.startsWith("time:"))edit.remove(key);
            edit.apply();queue.clear();current=-1;
        });
        choose(l("Cinema & Music","Phim và nhạc"),names.toArray(new String[0]),i->actions.get(i).run());
    }
    void pause(){
        if(player==null||!prepared)return;
        int pos=player.getCurrentPosition();
        if(pos>0)prefs.edit().putInt(positionKey,pos).apply();
        player.pause();
    }
    void close(){
        if(menu!=null)menu.dismiss();
        if(cinema!=null){pause();cinema.dismiss();}
    }
    void play(Uri uri,Runnable onReady){current=-1;start(uri,onReady);}
    private void start(Uri uri,Runnable onReady){
        close();
        Dialog dialog=new Dialog(host,android.R.style.Theme_Material_NoActionBar_Fullscreen);
        cinema=dialog;
        FrameLayout root=new FrameLayout(host);
        root.setBackgroundColor(Color.BLACK);
        VideoView video=new VideoView(host);
        player=video;prepared=false;
        positionKey="time:"+uri;
        root.addView(video,new FrameLayout.LayoutParams(-1,-1,Gravity.CENTER));
        TextView title=new TextView(host);
        title.setText("P O S T L A I N      /      "+(current<0?"MEDIA":(current+1)+"    ·    "+queue.size())+"\n\n"+title(uri));
        title.setPadding(32,0,32,0);title.setMaxLines(4);title.setEllipsize(android.text.TextUtils.TruncateAt.END);
        root.setBackground(new android.graphics.drawable.GradientDrawable(android.graphics.drawable.GradientDrawable.Orientation.TL_BR,new int[]{0xff24355f,0xff0e1424,0xff060914}));
        title.setTextColor(Color.WHITE);title.setTextSize(16);title.setGravity(Gravity.CENTER);
        root.addView(title,new FrameLayout.LayoutParams(-1,-1));
        Button exit=new Button(host);exit.setText(l("Close","Đóng"));
        root.addView(exit,new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.END));
        exit.setOnClickListener(v->dialog.dismiss());
        dialog.setContentView(root);
        MediaController controls=new MediaController(host);
        video.setMediaController(controls);
        controls.setAnchorView(root);
        root.setOnClickListener(v->{if(controls.isShowing())controls.hide();else controls.show(4500);});
        if(current>=0&&queue.size()>1)controls.setPrevNextListeners(
            current+1<queue.size()?v->playAt(current+1):null,current>0?v->playAt(current-1):null);
        dialog.setOnDismissListener(d->{
            controls.hide();
            if(player==video){pause();prepared=false;player=null;cinema=null;}
            video.stopPlayback();
        });
        video.setOnPreparedListener(mp->{
            if(player!=video||!dialog.isShowing())return;
            prepared=true;
            if(mp.getVideoWidth()>0){title.setVisibility(View.GONE);root.setBackgroundColor(Color.BLACK);}
            int pos=prefs.getInt(positionKey,0);
            if(pos>0&&pos<mp.getDuration()-1500)video.seekTo(pos);
            prefs.edit().putString("media",uri.toString()).apply();
            if(foreground&&!host.isFinishing()&&!host.isDestroyed())video.start();
            controls.show(4000);onReady.run();
        });
        video.setOnCompletionListener(mp->{
            if(player==video){
                prepared=false;prefs.edit().remove(positionKey).apply();
                boolean advance=current>=0&&current+1<queue.size()&&dialog.getWindow().getDecorView().hasWindowFocus();
                dialog.dismiss();if(advance)playAt(current+1);
            }
        });
        video.setOnErrorListener((mp,what,extra)->{
            if(player!=video)return true;
            prepared=false;dialog.dismiss();
            choose(l("Cannot play this format","Không phát được định dạng này"),new String[]{l("Open in another player","Mở bằng trình phát khác"),l("Choose another file","Chọn tệp khác")},i->{
                if(i==1){pick(false);return;}
                try{host.startActivity(new Intent(Intent.ACTION_VIEW,uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION));}
                catch(RuntimeException e){message("No compatible player");}
            });return true;
        });
        dialog.show();
        video.setVideoURI(uri);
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
        input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(16000)});
        AlertDialog d=new AlertDialog.Builder(host).setTitle(l("Notes","Ghi chú")).setView(input)
            .setPositiveButton(l("Save","Lưu"),(q,i)->{
                String value=input.getText().toString();
                if(!value.trim().isEmpty())prefs.edit().putString(key,value).apply();
                notes();
            }).setNegativeButton(l("Cancel","Hủy"),null).setNeutralButton(l("More","Thêm"),null).show();
        d.getButton(-3).setOnClickListener(v->choose(l("Note actions","Tác vụ"),new String[]{l("Share text","Chia sẻ"),l("Export .txt","Xuất .txt"),l("Delete","Xóa")},i->{
            String text=input.getText().toString();
            if(i==0)share(text);
            if(i==1){
                prefs.edit().putString("export",text).apply();
                try{host.startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT)
                    .addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain").putExtra(Intent.EXTRA_TITLE,"POSTLAIN.txt"),EXPORT);}
                catch(RuntimeException e){message("No document provider");}
            }
            if(i==2)new AlertDialog.Builder(host).setMessage(l("Delete this note?","Xóa ghi chú này?"))
                .setNegativeButton(l("Cancel","Hủy"),null).setPositiveButton(l("Delete","Xóa"),(q,w)->{
                    prefs.edit().remove(key).apply();d.dismiss();notes();
                }).show();
        }));
    }
}
