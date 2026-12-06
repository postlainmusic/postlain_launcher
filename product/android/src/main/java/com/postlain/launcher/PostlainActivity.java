package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.os.Bundle;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

/** Final startup isolation: font upload then exactly one render/present frame. */
public final class PostlainActivity extends Activity implements SurfaceHolder.Callback {
    private TextView status;
    private SurfaceView surface;
    private boolean loaded, tested;
    private long handle;
    private native long nativeCreate(int w,int h,boolean first,int[] error);
    private native int nativeFont(long h,byte[] atlas);
    private native int nativeSurface(long h,Surface s,int w,int he,long generation);
    private native int nativeForeground(long h);
    private native int nativeFrame(long h,long now);

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root=new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        surface=new SurfaceView(this);
        surface.setBackgroundColor(Color.BLACK);
        surface.getHolder().addCallback(this);
        root.addView(surface,new FrameLayout.LayoutParams(-1,-1));
        status=new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setBackgroundColor(0xE010141C);
        status.setTextSize(18f);
        status.setPadding(32,32,32,32);
        status.setText("POSTLAIN 1.0.10 • FRAME ISOLATION\n\nPreparing known-good bootstrap...");
        root.addView(status,new FrameLayout.LayoutParams(-1,-2));
        setContentView(root);
        status.postDelayed(()->{
            try { System.loadLibrary("postlain_product_android"); loaded=true; runIfReady(); }
            catch(Throwable t){ status.setText("LOAD EXCEPTION\n"+t); }
        },500);
    }

    private static byte[] font() {
        final int cw=12,ch=20,cols=16,rows=6;
        Bitmap b=Bitmap.createBitmap(cw*cols,ch*rows,Bitmap.Config.ARGB_8888);
        try {
            Canvas c=new Canvas(b);
            Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG);
            p.setTypeface(Typeface.MONOSPACE); p.setTextSize(16f); p.setColor(Color.WHITE);
            for(int code=32;code<128;++code){int i=code-32;c.drawText(String.valueOf((char)code),(i%cols)*cw+1f,(i/cols)*ch+16f,p);}
            int[] px=new int[b.getWidth()*b.getHeight()]; byte[] a=new byte[px.length];
            b.getPixels(px,0,b.getWidth(),0,0,b.getWidth(),b.getHeight());
            for(int i=0;i<px.length;++i)a[i]=(byte)(px[i]>>>24);
            return a;
        } finally { b.recycle(); }
    }

    private void runIfReady(){
        if(!loaded||tested||surface==null)return;
        Surface s=surface.getHolder().getSurface();
        if(s==null||!s.isValid()||surface.getWidth()<=0||surface.getHeight()<=0)return;
        tested=true;
        int[] e=new int[2];
        handle=nativeCreate(640,360,true,e);
        if(handle==0){status.setText("nativeCreate FAIL stage "+e[0]+" status "+e[1]);return;}
        int st=nativeSurface(handle,s,640,360,1);
        if(st!=0){status.setText("nativeSurface FAIL "+st);return;}
        st=nativeForeground(handle);
        if(st!=0){status.setText("nativeForeground FAIL "+st);return;}
        status.setText("KNOWN-GOOD BOOT PASS\n\nNext: nativeFont...");
        status.postDelayed(()->{
            int fs=nativeFont(handle,font());
            if(fs!=0){status.setText("nativeFont RETURNED "+fs);return;}
            status.setText("nativeFont PASS\n\nNext: ONE nativeFrame in 2 seconds...");
            status.postDelayed(()->{
                status.setText("nativeFont PASS\n\nCALLING ONE nativeFrame NOW...");
                status.postDelayed(()->{
                    int frame=nativeFrame(handle,System.nanoTime());
                    status.setText(frame==0
                        ?"POSTLAIN 1.0.10 • ONE FRAME PASS\n\nRender + ANativeWindow present survived."
                        :"nativeFrame RETURNED STATUS "+frame);
                },250);
            },2000);
        },1000);
    }

    @Override public void surfaceCreated(SurfaceHolder h){runIfReady();}
    @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int he){runIfReady();}
    @Override public void surfaceDestroyed(SurfaceHolder h){}
}
