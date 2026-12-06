package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.os.Bundle;
import android.util.Log;
import android.view.Choreographer;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * POSTLAIN Android product host.
 * Lifecycle is intentionally conservative: LAUNCHER only, stable system bars,
 * one native session per Activity lifetime, Surface attach/detach is independent
 * from session ownership, and the render loop performs no synchronous disk I/O.
 */
public final class PostlainActivity extends Activity
        implements SurfaceHolder.Callback, Choreographer.FrameCallback {
    private static final String TAG="POSTLAIN-Product";
    private SurfaceView surface;
    private TextView diagnostic;
    private long handle, generation;
    private int surfaceW, surfaceH, renderW=640, renderH=360;
    private boolean nativeLoaded, resumed, attached, framePending, destroyed;

    private native long nativeCreate(int w,int h,boolean first,int[] error);
    private native int nativeFont(long h,byte[] atlas);
    private native int nativeSurface(long h,Surface s,int w,int he,long generation);
    private native int nativeSurfaceLost(long h);
    private native int nativeFrame(long h,long now);
    private native int nativeKey(long h,int code,int action,long now);
    private native int nativeTouch(long h,int action,float x,float y,long now);
    private native boolean nativeNeedsOnboarding(long h);
    private native int nativeForeground(long h);
    private native int nativeBackground(long h);
    private native int nativeDestroy(long h);

    @Override protected void onCreate(Bundle state){
        super.onCreate(state);
        FrameLayout root=new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        surface=new SurfaceView(this);
        surface.setBackgroundColor(Color.BLACK);
        surface.getHolder().addCallback(this);
        surface.setFocusable(true);
        surface.setFocusableInTouchMode(true);
        root.addView(surface,new FrameLayout.LayoutParams(-1,-1));
        diagnostic=new TextView(this);
        diagnostic.setTextColor(Color.WHITE);
        diagnostic.setBackgroundColor(0xD010141C);
        diagnostic.setTextSize(14f);
        diagnostic.setPadding(24,24,24,24);
        diagnostic.setText("POSTLAIN Developer Preview\nStarting native experience...");
        root.addView(diagnostic,new FrameLayout.LayoutParams(-1,-2));
        setContentView(root);

        surface.setOnTouchListener((v,e)->{
            if(!attached||handle==0)return false;
            int a=e.getActionMasked();
            if(a!=MotionEvent.ACTION_DOWN&&a!=MotionEvent.ACTION_UP&&a!=MotionEvent.ACTION_MOVE)return false;
            int st=nativeTouch(handle,a,e.getX()*renderW/Math.max(1f,surfaceW),
                    e.getY()*renderH/Math.max(1f,surfaceH),e.getEventTime()*1000000L);
            if(st!=0)fail("touch",st); else persistOnboarding();
            return true;
        });

        // Load only after the Java UI exists. KL7 has independently verified this .so loads.
        diagnostic.post(()->{
            if(destroyed)return;
            try{
                System.loadLibrary("postlain_product_android");
                nativeLoaded=true;
                createSession();
                attachSurfaceIfReady();
            }catch(Throwable t){
                diagnostic.setText("POSTLAIN startup error\n"+t.getClass().getSimpleName()+": "+t.getMessage());
                Log.e(TAG,"startup",t);
            }
        });
    }

    private void createSession(){
        if(!nativeLoaded||handle!=0||destroyed)return;
        boolean first=getPreferences(MODE_PRIVATE).getBoolean("first_run",true);
        int[] error=new int[2];
        handle=nativeCreate(renderW,renderH,first,error);
        if(handle==0){diagnostic.setText("POSTLAIN bootstrap failed\nstage "+error[0]+" status "+error[1]);return;}
        int fs=nativeFont(handle,createFont());
        if(fs!=0)Log.w(TAG,"font status "+fs);
    }

    private void attachSurfaceIfReady(){
        if(handle==0||attached||surface==null||destroyed)return;
        Surface s=surface.getHolder().getSurface();
        int w=surface.getWidth(),h=surface.getHeight();
        if(s==null||!s.isValid()||w<=0||h<=0)return;
        surfaceW=w;surfaceH=h;
        int st=nativeSurface(handle,s,renderW,renderH,++generation);
        if(st!=0){fail("surface",st);return;}
        attached=true;
        if(resumed){
            st=nativeForeground(handle);
            if(st!=0){fail("foreground",st);return;}
        }
        // Present the first frame synchronously while startup state is known-good.
        // Do not hide diagnostics until pixels have actually reached ANativeWindow.
        final int firstFrame = nativeFrame(handle, System.nanoTime());
        if(firstFrame != 0){
            fail("first frame", firstFrame);
            return;
        }
        diagnostic.setVisibility(View.GONE);
        scheduleFrame();
    }

    private void scheduleFrame(){
        if(resumed&&attached&&handle!=0&&!framePending&&!destroyed){
            framePending=true; Choreographer.getInstance().postFrameCallback(this);
        }
    }
    private void stopFrames(){
        if(framePending)Choreographer.getInstance().removeFrameCallback(this);
        framePending=false;
    }
    private void fail(String where,int status){
        stopFrames();
        diagnostic.setVisibility(View.VISIBLE);
        diagnostic.setText("POSTLAIN runtime error\n"+where+" status "+status);
        Log.e(TAG,where+" status "+status);
    }
    private void persistOnboarding(){
        if(handle!=0&&!nativeNeedsOnboarding(handle)&&
           getPreferences(MODE_PRIVATE).getBoolean("first_run",true))
            getPreferences(MODE_PRIVATE).edit().putBoolean("first_run",false).apply();
    }

    @Override public void doFrame(long t){
        framePending=false;
        if(!resumed||!attached||handle==0||destroyed)return;
        int st=nativeFrame(handle,t);
        if(st!=0){fail("frame",st);return;}
        scheduleFrame();
    }
    @Override public void surfaceCreated(SurfaceHolder h){attachSurfaceIfReady();}
    @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int he){
        surfaceW=w;surfaceH=he;
        // Size changes do not destroy/recreate the native application session.
        // The compositor uses a stable 640x360 preview target and Surface remains borrowed.
        attachSurfaceIfReady();
    }
    @Override public void surfaceDestroyed(SurfaceHolder h){
        stopFrames();
        if(attached&&handle!=0){
            int st=nativeSurfaceLost(handle);
            if(st!=0)Log.w(TAG,"surface detach "+st);
        }
        attached=false;
    }
    @Override protected void onResume(){
        super.onResume(); resumed=true;
        if(attached&&handle!=0){
            int st=nativeForeground(handle);
            if(st!=0){fail("resume foreground",st);return;}
        }
        scheduleFrame();
    }
    @Override protected void onPause(){
        resumed=false; stopFrames();
        if(handle!=0){
            int st=nativeBackground(handle);
            if(st!=0)Log.w(TAG,"background "+st);
        }
        super.onPause();
    }
    @Override public boolean dispatchKeyEvent(KeyEvent e){
        if(!attached||handle==0)return super.dispatchKeyEvent(e);
        int a=e.getAction();
        if(a!=KeyEvent.ACTION_DOWN&&a!=KeyEvent.ACTION_UP)return super.dispatchKeyEvent(e);
        int st=nativeKey(handle,e.getKeyCode(),a,e.getEventTime()*1000000L);
        if(st!=0)fail("key",st); else persistOnboarding();
        return true;
    }
    @Override protected void onDestroy(){
        destroyed=true; stopFrames();
        if(attached&&handle!=0){ voidDetach(); }
        if(handle!=0){
            int st=nativeDestroy(handle);
            if(st!=0)Log.w(TAG,"destroy "+st);
            handle=0;
        }
        super.onDestroy();
    }
    private void voidDetach(){
        int st=nativeSurfaceLost(handle);
        if(st!=0)Log.w(TAG,"destroy detach "+st);
        attached=false;
    }

    private static byte[] createFont(){
        final int cw=12,ch=20,cols=16,rows=6;
        Bitmap b=Bitmap.createBitmap(cw*cols,ch*rows,Bitmap.Config.ARGB_8888);
        try{
            Canvas c=new Canvas(b); Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG);
            p.setTypeface(Typeface.MONOSPACE);p.setTextSize(16f);p.setColor(Color.WHITE);
            for(int code=32;code<128;++code){int i=code-32;c.drawText(String.valueOf((char)code),(i%cols)*cw+1f,(i/cols)*ch+16f,p);}
            int[] px=new int[b.getWidth()*b.getHeight()];byte[] a=new byte[px.length];
            b.getPixels(px,0,b.getWidth(),0,0,b.getWidth(),b.getHeight());
            for(int i=0;i<px.length;++i)a[i]=(byte)(px[i]>>>24);
            return a;
        }finally{b.recycle();}
    }
}
