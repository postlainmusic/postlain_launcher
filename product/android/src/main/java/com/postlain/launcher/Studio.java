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
    private boolean prepared;
    private static final String[] styles={"Eclipse","Aurora","Solar flare","Moonlight"};
    Studio(Activity host,IntConsumer theme){
        this.host=host;
        this.theme=theme;
        prefs=host.getSharedPreferences("postlain.studio",Context.MODE_PRIVATE);
    }
    void account(String id){
        close();
        prefs=host.getSharedPreferences("postlain.studio."+Uri.encode(id),Context.MODE_PRIVATE);
    }
    int palette(){return prefs.getInt("palette",0);}
    private void message(String text){Toast.makeText(host,text,Toast.LENGTH_SHORT).show();}
    private void choose(String title,String[] rows,IntConsumer action){
        menu=new AlertDialog.Builder(host,android.R.style.Theme_Material_Dialog_Alert)
            .setTitle(title).setItems(rows,(d,i)->action.accept(i)).setNegativeButton("Close",null).show();
    }
    void show(){
        choose("POSTLAIN   /   Studio",new String[]{"Cinema & Music","Notes","Appearance   ·   "+styles[palette()],"Share a file"},i->{
            if(i==0)media();
            if(i==1)notes();
            if(i==2)choose("Appearance",styles,n->{
                theme.accept(n);
                prefs.edit().putInt("palette",n).apply();
            });
            if(i==3)pick(true);
        });
    }
    private void pick(boolean share){
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
            .setType("*/*").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        if(!share)intent.putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"video/*","audio/*"});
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
                message("Saved");return;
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
        }catch(IOException|RuntimeException e){message("File access unavailable");}
    }
    void share(String text){
        try{host.startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND)
            .setType("text/plain").putExtra(Intent.EXTRA_TEXT,text),"Share"));}
        catch(RuntimeException e){message("No compatible app");}
    }
    private void media(){
        String last=prefs.getString("media","");
        if(last.isEmpty()){pick(false);return;}
        choose("Cinema & Music",new String[]{"Resume last track or film","Open file","Forget last session"},i->{
            if(i==0)play(Uri.parse(last),()->{});
            if(i==1)pick(false);
            if(i==2)prefs.edit().remove("media").remove("time:"+last).apply();
        });
    }
    void pause(){
        if(player==null||!prepared)return;
        int pos=player.getCurrentPosition();
        if(pos>0)prefs.edit().putInt(positionKey,pos).apply();
        player.pause();
    }
    void close(){if(menu!=null)menu.dismiss();if(cinema!=null)cinema.dismiss();}
    void play(Uri uri,Runnable onReady){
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
        title.setText("POSTLAIN    /    MEDIA");
        title.setTextColor(Color.WHITE);title.setTextSize(16);title.setGravity(Gravity.CENTER);
        root.addView(title,new FrameLayout.LayoutParams(-1,-1));
        Button exit=new Button(host);exit.setText("Close");
        root.addView(exit,new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.END));
        exit.setOnClickListener(v->dialog.dismiss());
        dialog.setContentView(root);
        MediaController controls=new MediaController(host);
        video.setMediaController(controls);
        controls.setAnchorView(root);
        root.setOnClickListener(v->{if(controls.isShowing())controls.hide();else controls.show(4500);});
        dialog.setOnDismissListener(d->{
            controls.hide();
            if(player==video){pause();prepared=false;player=null;cinema=null;}
            video.stopPlayback();
        });
        video.setOnPreparedListener(mp->{
            if(player!=video||!dialog.isShowing())return;
            prepared=true;
            if(mp.getVideoWidth()>0)title.setVisibility(View.GONE);
            int pos=prefs.getInt(positionKey,0);
            if(pos>0&&pos<mp.getDuration()-1500)video.seekTo(pos);
            prefs.edit().putString("media",uri.toString()).apply();
            if(host.hasWindowFocus()||dialog.getWindow().getDecorView().hasWindowFocus())video.start();
            controls.show(4000);onReady.run();
        });
        video.setOnCompletionListener(mp->{
            if(player==video){prepared=false;prefs.edit().remove(positionKey).apply();dialog.dismiss();}
        });
        video.setOnErrorListener((mp,what,extra)->{
            dialog.dismiss();
            choose("Cannot play this format",new String[]{"Open in another player","Choose another file"},i->{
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
        names.add("＋   New note");
        for(String k:keys){
            String line=prefs.getString(k,"").trim().split("\\n",2)[0];
            names.add(line.isEmpty()?"Untitled":line.substring(0,Math.min(50,line.length())));
        }
        choose("Notes   ·   on this device",names.toArray(new String[0]),i->{
            if(i==0&&keys.size()>=100){message("100 notes saved. Export or remove a note first.");return;}
            edit(i==0?"note."+System.currentTimeMillis():keys.get(i-1));
        });
    }
    private void edit(String key){
        EditText input=new EditText(host);
        input.setHint("Write a note");input.setMinLines(3);input.setMaxLines(10);
        input.setGravity(Gravity.TOP);input.setText(prefs.getString(key,""));
        input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(16000)});
        AlertDialog d=new AlertDialog.Builder(host).setTitle("Notes").setView(input)
            .setPositiveButton("Save",(q,i)->{
                String value=input.getText().toString();
                if(!value.trim().isEmpty())prefs.edit().putString(key,value).apply();
                notes();
            }).setNegativeButton("Cancel",null).setNeutralButton("More",null).show();
        d.getButton(-3).setOnClickListener(v->choose("Note actions",new String[]{"Share text","Export .txt","Delete"},i->{
            String text=input.getText().toString();
            if(i==0)share(text);
            if(i==1){
                prefs.edit().putString("export",text).apply();
                try{host.startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT)
                    .addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain").putExtra(Intent.EXTRA_TITLE,"POSTLAIN.txt"),EXPORT);}
                catch(RuntimeException e){message("No document provider");}
            }
            if(i==2)new AlertDialog.Builder(host).setMessage("Delete this note?")
                .setNegativeButton("Cancel",null).setPositiveButton("Delete",(q,w)->{
                    prefs.edit().remove(key).apply();d.dismiss();notes();
                }).show();
        }));
    }
}
