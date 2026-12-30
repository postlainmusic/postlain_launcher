package com.postlain.qualification;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Instrumentation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;
import android.widget.ListView;
import java.io.File;
import java.io.FileOutputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.concurrent.Callable;
import java.util.concurrent.FutureTask;

/** Emulator-only instrumentation. Built separately with a disposable signing key.
 * No real accounts, network exchange, signed leases or authentication state on disk. */
public final class LauncherJourney extends Instrumentation {
    private Activity activity;
    private static final String PKG="com.postlain.launcher";
    private Object field(String name) throws Exception {
        Field f=activity.getClass().getDeclaredField(name);
        f.setAccessible(true);
        return f.get(activity);
    }
    private Object call(String name,Class<?>[] types,Object... args) throws Exception {
        Method m=activity.getClass().getDeclaredMethod(name,types);
        m.setAccessible(true);
        return m.invoke(activity,args);
    }
    private <T> T ui(Callable<T> action) throws Exception {
        FutureTask<T> task=new FutureTask<>(action);
        runOnMainSync(task);
        return task.get();
    }
    private void until(String stage,Callable<Boolean> ready) throws Exception {
        for(int i=0;i<100;i++){
            if(ui(ready))return;
            SystemClock.sleep(150);
        }
        throw new AssertionError(stage);
    }
    private boolean ready() throws Exception {
        return (boolean)field("resumed")&&(boolean)field("attached")&&!(boolean)field("faulted")
            &&(long)field("handle")!=0;
    }
    private int route() throws Exception {
        return (int)call("nativeCurrentRoute",new Class<?>[]{long.class},field("handle"));
    }
    private void expect(int id) throws Exception {
        until("route "+id,()->ready()&&route()==id);
    }
    private void tap(float x,float y) throws Exception {
        ui(()->{
            View v=(View)field("surface");
            long now=SystemClock.uptimeMillis();
            for(int action:new int[]{MotionEvent.ACTION_DOWN,MotionEvent.ACTION_UP}){
                MotionEvent e=MotionEvent.obtain(now,now+action,action,v.getWidth()*x,v.getHeight()*y,0);
                try{if(!v.dispatchTouchEvent(e))throw new AssertionError("surface rejected input");}
                finally{e.recycle();}
            }
            return true;
        });
        SystemClock.sleep(420);
    }
    private void capture(String name) throws Exception {
        String raster=ui(()->{
            int w=(int)field("surfaceW"),h=(int)field("surfaceH");
            int rw=(int)field("renderW"),rh=(int)field("renderH");
            if(w<=0||h<=0||rw<=0||rh<=0)
                throw new AssertionError("Missing rendered surface on "+name);
            if((long)w*h<=3200000L&&Math.max(w,h)<=4096&&(rw!=w||rh!=h))
                throw new AssertionError("Unexpected downscale on "+name+": "+rw+"x"+rh+" of "+w+"x"+h);
            return rw+"x"+rh+" of "+w+"x"+h;
        });
        long deadline=SystemClock.uptimeMillis()+5000L;
        Bitmap shot=null;
        int w=0,h=0;
        for(;;){
            if(shot!=null){shot.recycle();shot=null;}
            shot=getUiAutomation().takeScreenshot();
            if(shot!=null){
                w=shot.getWidth();h=shot.getHeight();
                if(w<128||h<128||("personal".equals(name)&&h<=w)||("console".equals(name)&&w<=h)){
                    shot.recycle();
                    throw new AssertionError("Unexpected screenshot dimensions on "+name+": "+w+"x"+h);
                }
                // Reject blank/solid frames without enforcing a color palette or image fixture.
                java.util.HashSet<Integer> colors=new java.util.HashSet<>();
                for(int y=1;y<20;y++)for(int x=1;x<20;x++)
                    colors.add(shot.getPixel(w*x/20,h*y/20)&0x00f0f0f0);
                if(colors.size()>=4)break;
            }
            if(SystemClock.uptimeMillis()>=deadline){
                if(shot!=null)shot.recycle();
                throw new AssertionError(shot==null?"No screenshot on "+name:"Blank screenshot on "+name);
            }
            SystemClock.sleep(100);
        }
        try{
            File directory=activity.getExternalFilesDir(null);
            if(directory==null)throw new AssertionError("Screenshot directory unavailable on "+name);
            File evidence=new File(directory,name+".png");
            try(FileOutputStream out=new FileOutputStream(evidence)){
                if(!shot.compress(Bitmap.CompressFormat.PNG,100,out))
                    throw new AssertionError("Could not write evidence on "+name);
            }
            if(evidence.length()<128)throw new AssertionError("Empty screenshot evidence on "+name);
            android.util.Log.i("POSTLAIN-Journey",name+": raster "+raster+", screenshot "+w+"x"+h);
        }finally{shot.recycle();}
    }
    private android.content.IntentFilter appFilter(){
        android.content.IntentFilter f=new android.content.IntentFilter(Intent.ACTION_MAIN);
        f.addCategory(Intent.CATEGORY_LAUNCHER);
        f.addCategory(Intent.CATEGORY_INFO);
        return f;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    @Override public void onStart(){
        Bundle report=new Bundle();
        try{
            Intent launch=new Intent(Intent.ACTION_MAIN).setClassName(PKG,PKG+".PostlainActivity")
                .addCategory(Intent.CATEGORY_LAUNCHER).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            getTargetContext().getSharedPreferences("postlain_installed_apps", Context.MODE_PRIVATE)
                .edit().putString("entries","[{\"package\":\"com.android.settings\",\"label\":\"Settings\"}]").commit();
            activity=startActivitySync(launch);
            until("surface",this::ready);
            until("identity frame",()->ready()&&(boolean)call("nativeIdentityPresented",new Class<?>[]{long.class},field("handle")));
            expect(0);
            // Supply only the post-auth callback in this isolated, offline test process.
            ui(()->{call("unlockVerifiedIdentity",new Class<?>[]{String.class},"instrumentation");return true;});
            SystemClock.sleep(550);
            tap(.5f,.77f);
            tap(.5f,.54f);
            expect(1);
            capture("console");
            tap(.47f,.075f);
            until("studio menu",()->{
                Object studio=field("studio");
                Field menu=studio.getClass().getDeclaredField("menu");
                menu.setAccessible(true);
                AlertDialog dialog=(AlertDialog)menu.get(studio);
                if(dialog==null||!dialog.isShowing())return false;
                if(dialog.getListView().getCount()!=5)throw new AssertionError("studio actions");
                dialog.dismiss();return true;
            });
            ActivityMonitor opened=addMonitor(appFilter(),new ActivityResult(Activity.RESULT_OK,null),true);
            tap(.145f,.53f);
            removeMonitor(opened);
            if(opened.getHits()==0)throw new AssertionError("pinned app intent");
            expect(1);
            tap(.21f,.795f);expect(6);
            tap(.24f,.82f);
            until("overlay running",()->(boolean)field("overlayEnabled")&&overlayServiceRunning());
            capture("overlay");
            ui(()->{call("stopOverlay",new Class<?>[0]);return true;});
            until("overlay dismissed",()->!(boolean)field("overlayEnabled")&&!overlayServiceRunning());
            tap(.51f,.095f);expect(2);
            ui(()->{
                int status=(int)call("nativeLibraryAdd",new Class<?>[]{long.class,String.class,String.class,String.class,boolean.class},
                    field("handle"),"content://fixture/doc/1","Travel notes","text/plain",true);
                if(status!=0)throw new AssertionError("add file "+status);
                call("handleProductAction",new Class<?>[0]);
                if(!activity.getPreferences(Context.MODE_PRIVATE).getString("library","").contains("Travel notes"))
                    throw new AssertionError("file was not saved");
                return true;
            });
            tap(.67f,.22f);expect(2);capture("library");
            tap(.84f,.22f);expect(6);
            tap(.76f,.82f);expect(1);
            tap(.90f,.075f);expect(5);
            capture("settings");
            tap(.5f,.94f);expect(1);
            tap(.80f,.075f);
            until("app list",()->field("drawer")!=null&&((AlertDialog)field("drawer")).isShowing());
            ui(()->{
                AlertDialog dialog=(AlertDialog)field("drawer");
                dialog.dismiss();return true;
            });
            tap(.87f,.89f);
            until("personal",()->ready()&&route()==1&&(int)field("surfaceH")>(int)field("surfaceW"));
            until("portrait workspace laid out",()->{
                android.view.ViewGroup panel=(android.view.ViewGroup)field("workspace");
                if(!panel.isShown()||panel.getChildCount()!=2||panel.isLayoutRequested())return false;
                View clock=panel.getChildAt(0);
                android.widget.ScrollView tray=(android.widget.ScrollView)panel.getChildAt(1);
                return clock.isShown()&&clock.getHeight()>0&&tray.isShown()&&tray.getHeight()>0
                    &&((android.view.ViewGroup)tray.getChildAt(0)).getChildCount()>0;
            });
            waitForIdleSync();
            SystemClock.sleep(2400);
            capture("personal");
            tap(.83f,.82f);expect(5);capture("portrait-settings");
            tap(.50f,.94f);expect(1);
            tap(.155f,.83f);expect(2);
            tap(.84f,.22f);expect(1);
            tap(.5f,.93f);
            until("console",()->ready()&&route()==1&&(int)field("surfaceW")>(int)field("surfaceH"));
            report.putString("journey","PASS");
            finish(Activity.RESULT_OK,report);
        }catch(Throwable failure){
            android.util.Log.e("POSTLAIN-Journey","Failed",failure);
            report.putString("journey","FAIL "+failure.toString());
            finish(Activity.RESULT_CANCELED,report);
        }
    }
    private boolean overlayServiceRunning() throws Exception{
        Class<?> cls=Class.forName("com.postlain.launcher.OverlayWindowService",true,activity.getClassLoader());
        return (boolean)cls.getMethod("isRunning").invoke(null);
    }
}