package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Choreographer;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

/** Bounded frame-loop canary. No font/input/lifecycle native teardown. */
public final class PostlainActivity extends Activity implements SurfaceHolder.Callback, Choreographer.FrameCallback {
    private TextView status; private SurfaceView surface;
    private boolean loaded,tested,running; private long handle; private int frames;
    private long started;
    private native long nativeCreate(int w,int h,boolean first,int[] error);
    private native int nativeSurface(long h,Surface s,int w,int he,long gen);
    private native int nativeForeground(long h);
    private native int nativeFrame(long h,long now);

    @Override protected void onCreate(Bundle state){
        super.onCreate(state);
        FrameLayout root=new FrameLayout(this); root.setBackgroundColor(Color.BLACK);
        surface=new SurfaceView(this); surface.setBackgroundColor(Color.BLACK);
        surface.getHolder().addCallback(this); root.addView(surface,new FrameLayout.LayoutParams(-1,-1));
        status=new TextView(this); status.setTextColor(Color.WHITE); status.setBackgroundColor(0xE010141C);
        status.setTextSize(18f); status.setPadding(32,32,32,32);
        status.setText("POSTLAIN 1.0.11 • FRAME LOOP CANARY\n\nPreparing...");
        root.addView(status,new FrameLayout.LayoutParams(-1,-2)); setContentView(root);
        status.postDelayed(()->{try{System.loadLibrary("postlain_product_android");loaded=true;runIfReady();}
        catch(Throwable t){status.setText("LOAD EXCEPTION\n"+t);}},500);
    }
    private void runIfReady(){
        if(!loaded||tested||surface==null)return;
        Surface s=surface.getHolder().getSurface(); if(s==null||!s.isValid())return;
        tested=true; int[] e=new int[2]; handle=nativeCreate(640,360,true,e);
        if(handle==0){status.setText("nativeCreate FAIL "+e[0]+"/"+e[1]);return;}
        int st=nativeSurface(handle,s,640,360,1); if(st!=0){status.setText("surface FAIL "+st);return;}
        st=nativeForeground(handle); if(st!=0){status.setText("foreground FAIL "+st);return;}
        status.setText("BOOT PASS\n\nStarting bounded Choreographer loop in 1 second...");
        status.postDelayed(()->{frames=0;started=System.nanoTime();running=true;Choreographer.getInstance().postFrameCallback(this);},1000);
    }
    @Override public void doFrame(long t){
        if(!running)return;
        int st=nativeFrame(handle,t); if(st!=0){running=false;status.setText("FRAME LOOP RETURNED "+st+" at frame "+frames);return;}
        frames++;
        long elapsed=System.nanoTime()-started;
        if(frames%30==0)status.setText("POSTLAIN 1.0.11 • LOOP RUNNING\n\nFrames PASS: "+frames+"\nElapsed: "+(elapsed/1000000L)+" ms");
        if(frames>=300||elapsed>=10000000000L){running=false;status.setText("POSTLAIN 1.0.11 • FRAME LOOP PASS\n\n"+frames+" consecutive frames survived.\nNo lifecycle teardown/input tested.");return;}
        Choreographer.getInstance().postFrameCallback(this);
    }
    @Override public void surfaceCreated(SurfaceHolder h){runIfReady();}
    @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int he){runIfReady();}
    @Override public void surfaceDestroyed(SurfaceHolder h){running=false;}
}
