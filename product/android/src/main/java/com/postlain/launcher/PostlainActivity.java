package com.postlain.launcher;

import android.app.Activity;
import android.app.AlertDialog;
import android.Manifest;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.os.Build;
import android.os.Environment;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.ActivityInfo;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.os.Handler;
import android.os.Looper;
import android.view.HapticFeedbackConstants;
import android.view.InputDevice;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import android.provider.Settings;
import android.graphics.PixelFormat;
import android.view.Gravity;
import android.view.WindowManager;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.Toast;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.os.Bundle;
import android.util.Log;
import com.postlain.framework.ecosystem.PostlainNativeIdentityClient;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import android.view.Choreographer;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import com.google.zxing.BarcodeFormat;
import com.google.zxing.common.BitMatrix;
import com.google.zxing.qrcode.QRCodeWriter;

/**
 * POSTLAIN Android product host.
 * Lifecycle is intentionally conservative: LAUNCHER only, stable system bars,
 * one native session per Activity lifetime, Surface attach/detach is independent
 * from session ownership, and the render loop performs no synchronous disk I/O.
 */
public final class PostlainActivity extends androidx.activity.ComponentActivity
        implements SurfaceHolder.Callback, Choreographer.FrameCallback {
    private static final String TAG="POSTLAIN-Product";
    private static final int NOTIFICATION_PERMISSION_REQUEST=42;
    private static final int HOST_ACTION_GOOGLE_SIGN_IN=1,HOST_ACTION_OPEN_URL=2,HOST_ACTION_PERMISSION=3,HOST_ACTION_SETTINGS=4,HOST_ACTION_INSTALL_UPDATE=5,HOST_ACTION_ENTER=6,HOST_ACTION_HOME=7;
    private static final String NOTIFICATION_CHANNEL="postlain_events";
    private static final int REQUEST_LAUNCHERDATA_TREE=0x5054;
    private static final String PREF_LAUNCHERDATA_TREE="launcherdata_tree";
    private SurfaceView surface;
    private final Handler mainHandler=new Handler(Looper.getMainLooper());
    private long handle, generation, lastFrameTime;
    private boolean identityUnlocked,identityBusy;
    private String startupProfileId="",startupProfileName="";
    private boolean startupChimePlayed;
    private long pendingHostActionHandle;
    private int pendingHostAction;
    private int surfaceW, surfaceH, renderW=640, renderH=360;
    private boolean nativeLoaded, resumed, attached, framePending, destroyed, surfaceReady;
    private boolean nativeSessionCreating;
    private boolean hasPresentedFrame, faulted;
    private int healthyFrames;
    // Process/Activity-local marker. Persistent boot count is crash-loop evidence across launches,
    // never a substitute for knowing whether this Activity already marked its one attempt.
    private ExecutorService identityIo;
    private final ExecutorService updateIo=Executors.newSingleThreadExecutor();
    private int shelfRevision;
    private native int nativeShelfIcon(long h,int slot,String pkg,int[] pixels);
    private native int nativeContentOpened(long h,String uri);
    private native void nativeRecentFile(long h,boolean file);

    private Odyssey odyssey;
    private long displayed=-1;
    private native long nativeDisplayRevision(long h);
    private native byte[] nativeDisplayNodes(long h);
    private void syncDisplay(){
        if(odyssey==null)return;
        long revision=identityUnlocked&&handle!=0&&attached&&!faulted?nativeDisplayRevision(handle):0;
        if(revision==displayed)return;
        displayed=revision;
        if(revision==0){odyssey.clearScene();return;}
        odyssey.present(nativeDisplayNodes(handle),nativeCurrentRoute(handle),surfaceW,surfaceH,renderW,renderH);
    }
    private void resetDisplay(){
        displayed=-1;
        if(odyssey!=null)odyssey.clearScene();
    }

    private void refreshShelf(){
        final int revision=++shelfRevision;
        final long session=handle;
        pickerIo.execute(()->{
            java.util.List<InstalledAppStore.Entry> pins=InstalledAppStore.load(this);
            int count=Math.min(4,pins.size());
            int[][] pixels=new int[count][];
            for(int i=0;i<count;i++){
                Bitmap icon=null;
                try{
                    android.graphics.drawable.Drawable art=getPackageManager().getApplicationIcon(pins.get(i).pkg).mutate();
                    icon=Bitmap.createBitmap(384,384,Bitmap.Config.ARGB_8888);
                    art.setBounds(0,0,384,384);
                    art.draw(new Canvas(icon));
                    pixels[i]=new int[384*384];
                    icon.getPixels(pixels[i],0,384,0,0,384,384);
                }catch(PackageManager.NameNotFoundException|RuntimeException unavailable){
                    pixels[i]=null;
                }finally{if(icon!=null)icon.recycle();}
            }
            mainHandler.post(()->{
                if(destroyed||handle==0||handle!=session||revision!=shelfRevision)return;
                odyssey.shelf(pixels);
                boolean changed=false;
                for(int i=0;i<count;i++)if(pixels[i]!=null)
                    changed|=nativeShelfIcon(handle,i,pins.get(i).pkg,pixels[i])==0;
                if(changed&&nativeCurrentRoute(handle)==1){nativeRefreshLibrary(handle);wakeFrames();}
            });
        });
    }
    private PostlainNativeIdentityClient identityClient;
    private PostlainPermissionCenter permissionCenter;
    private boolean permissionBootstrap;
    private PostlainQrScanner qrScanner;
    private DistributionCoordinator distribution;
    private ProductUpdateManager productUpdates;
    private ModuleAutoUpdateManager moduleUpdates;

    private native long nativeCreate(int w,int h,boolean first,boolean contrast,String library,String startupModule,int[] error);
    private native int nativeLibraryAdd(long h,String uri,String title,String mime,boolean redraw);
    private native int nativeRefreshLibrary(long h);
    private native String nativeTakeLibrary(long h);
    private native String nativeTakeOpenUri(long h);
    private Studio studio;
    private native int nativePalette(long h,int palette);
    private native int nativeTakeCommand(long h);
    private native int nativeTakeHostAction(long h);
    private native String nativeTakeHostActionPayload(long h);
    private native int nativeSearch(long h,String query);
    private native boolean nativeHighContrast(long h);
    private native int nativeFont(long h,byte[] atlas);
    private native int nativeStartupIcon(long h,int[] argb,int width,int height);
    private native int nativeUnicodeFont(long h,int[] codepoints,byte[] atlas,int glyphWidth,int glyphHeight,int columns);
    private native int nativeSurface(long h,Surface s,int w,int he,long generation);
    private native int nativeSurfaceLost(long h);
    private native boolean nativeIdentityPresented(long h);
    private native int nativeFrame(long h,long now);
    private native int nativeKey(long h,int code,int action,long now);
    private native int nativeTouch(long h,int action,float x,float y,long now);
    private int resizeRoute;
    private native int nativeCurrentRoute(long h);
    private native int nativeRestoreRoute(long h,int route);
    private native boolean nativeTimelineActive(long h);
    private native boolean nativeNavigateBack(long h);
    private native int nativeAppOpened(long h,String pkg);
    private long animateUntil;
    private native boolean nativeNeedsOnboarding(long h);
    private native int nativeIdentityVerified(long h);
    private native int nativeIdentityProfile(long h,String name,String id);
    private native int nativeIdentityAvatar(long h,int[] argb,int w,int hgt);
    private native int nativeIdentityLocked(long h);
    private native int nativeForeground(long h);
    private native int nativeBackground(long h);
    private native int nativeDestroy(long h);
    private native int nativeRecover(int component,int status);
    private native void nativeRecovered(int component);
    private native String nativeRecoveryMessage(int component,int action);
    private native String nativeDiagnostics();
    private native boolean nativeLibraryRejected(long h);
    private native int nativeMode(long h);
    private native int nativeSetMode(long h,int mode);
    private native int nativeInputSource(long h,int source,String name);
    private native boolean nativeTakeHaptic(long h);
    private native int nativeTipSeen(long h);
    private native int nativeSetTipSeen(long h,int seen);
    private native short[] nativeStartupChime(long h);
    private native String nativeAccessibility(long h);
    private native int nativeSetAccessibility(long h,String text);
    private native int nativeOverlayCapability(long h,boolean available);
    private native int nativeNotificationCapability(long h,boolean available);
    private native int nativeInstalledAdd(long h,String pkg,String label);
    private native String nativeTakeLaunchPackage(long h);
    private native int nativeDistributionBegin(long h,String id,String objectKey,String targetDirectory,long version,long size,long digest,long minimumAbi,int kind,long capabilities,String sha256,long platformAbi);
    private native int nativeDistributionCommit(long h,String sha256,boolean activationOk);
    private native int nativeDistributionAbort(long h);
    private native long nativePlatformAbi(long h);
    private native int nativeModuleImage(long h,String uri,long revision,int[] argb,int width,int height);
    private native long nativeHostActionRequest(long h,int action,long requiredCapability,long deadlineNs);
    private native int nativeHostActionStart(long h,long actionHandle);
    private native int nativeHostActionComplete(long h,long actionHandle,int status);

    @Override protected void onCreate(Bundle state){
        super.onCreate(state);
        studio=new Studio(this,n->{
            if(handle!=0&&identityUnlocked){
                int st=nativePalette(handle,n);
                if(st!=0){fail("appearance",st);return;}
                wakeFrames();
            }
        });
        // Console is the production boot mode. Lock it before creating the Surface so startup never flashes portrait.
        SharedPreferences bootPrefs=getPreferences(MODE_PRIVATE);
        final int bootMode=bootPrefs.contains("mode")?bootPrefs.getInt("mode",1):1;
        setRequestedOrientation(bootMode==1?ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE:ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        FrameLayout root=new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        surface=new SurfaceView(this);
        // Do not add an opaque View background over the native Surface contents.
        surface.getHolder().addCallback(this);
        surface.setFocusable(true);
        surface.setFocusableInTouchMode(true);
        root.addView(surface,new FrameLayout.LayoutParams(-1,-1));
        odyssey=new Odyssey(this,(x,y)->{
            if(!resumed||faulted||!attached||handle==0||!identityUnlocked)return;
            long now=android.os.SystemClock.uptimeMillis();
            for(int action:new int[]{MotionEvent.ACTION_DOWN,MotionEvent.ACTION_UP}){
                MotionEvent event=MotionEvent.obtain(now,now,action,x,y,0);
                try{surface.dispatchTouchEvent(event);}finally{event.recycle();}
            }
        });
        odyssey.options=slot->{
            if(handle==0||!identityUnlocked||nativeCurrentRoute(handle)!=1)return;
            java.util.List<InstalledAppStore.Entry> games=InstalledAppStore.load(this);
            if(slot>=0&&slot<games.size())gameOptions(games.get(slot).pkg);
        };
        root.addView(odyssey,new FrameLayout.LayoutParams(-1,-1));
        workspace=new android.widget.LinearLayout(this);
        workspace.setOrientation(android.widget.LinearLayout.VERTICAL);
        workspace.setVisibility(View.GONE);
        root.addView(workspace);
        setContentView(root);
        // WindowInsetsController is backed by DecorView. Calling it before setContentView()
        // can crash during Activity creation on Android 11+ (observed on API 34).
        if(bootMode==1)applyFullscreen();
        identityIo=Executors.newSingleThreadExecutor();
        identityClient=new PostlainNativeIdentityClient(this,identityIo,androidx.core.content.ContextCompat.getMainExecutor(this));
        permissionCenter=new PostlainPermissionCenter(this);
        qrScanner=new PostlainQrScanner(this);
        distribution=new DistributionCoordinator(this,updateIo,androidx.core.content.ContextCompat.getMainExecutor(this),new DistributionCoordinator.NativeTransaction(){
            @Override public int begin(String id,String objectKey,String targetDirectory,long version,long size,long digest,long minimumAbi,int kind,long capabilities,String sha256,long platformAbi){
                return handle==0?1:nativeDistributionBegin(handle,id,objectKey,targetDirectory,version,size,digest,minimumAbi,kind,capabilities,sha256,platformAbi);
            }
            @Override public int commit(String sha256,boolean activationOk){
                return handle==0?1:nativeDistributionCommit(handle,sha256,activationOk);
            }
            @Override public void abort(){if(handle!=0)nativeDistributionAbort(handle);}
        });
        productUpdates=new ProductUpdateManager(this,updateIo,androidx.core.content.ContextCompat.getMainExecutor(this),distribution);
        moduleUpdates=new ModuleAutoUpdateManager(this,updateIo,distribution);
        restoreIdentityLease();
        // Production builds opportunistically check the signed catalog after startup.
        // Android still owns the final install-consent UI for sideloaded updates.
        mainHandler.postDelayed(()->checkForProductUpdate(true),2500);
        // Downloadable modules/data update independently of the APK. A module is
        // activated only after signed-catalog, SHA-256, ABI/policy and native checks pass.
        mainHandler.postDelayed(()->{
            if(moduleUpdates!=null&&!destroyed&&handle!=0)moduleUpdates.check(nativePlatformAbi(handle));
        },3200);

        // Permissions are capability-driven. Startup never requests optional module access.
        if(hasAllFilesAccess()&&!LauncherdataStore.ensureLayout())Log.w(TAG,"launcherdata layout unavailable");
        surface.setOnTouchListener((v,e)->{
            if(!resumed||faulted||!attached||handle==0)return false;
            stopChime();
            int a=e.getActionMasked();
            if(a!=MotionEvent.ACTION_DOWN&&a!=MotionEvent.ACTION_UP&&a!=MotionEvent.ACTION_MOVE)return false;
            int st=nativeTouch(handle,a,e.getX()*renderW/Math.max(1f,surfaceW),
                    e.getY()*renderH/Math.max(1f,surfaceH),e.getEventTime()*1000000L);
            if(a==MotionEvent.ACTION_DOWN)nativeInputSource(handle,0,null);
            if(st!=0)fail("touch",st); else handleProductAction();
            return true;
        });

        // Load only after the Java UI exists. KL7 has independently verified this .so loads.
        mainHandler.post(()->{
            if(destroyed)return;
            try{
                System.loadLibrary("postlain_product_android");
                nativeLoaded=true;
                // Actual bootstrap starts only with nonzero surfaceChanged dimensions.
                startForSurfaceIfReady();
            }catch(Throwable t){
                Log.e(TAG,"startup",t);
            }
        });
    }

    /** Single Android boundary for semantic module/host actions. */
    private boolean dispatchHostAction(int action,String payload){
        final long actionHandle=handle==0?0:nativeHostActionRequest(handle,action,hostActionCapability(action),System.nanoTime()+30_000_000_000L);
        if(actionHandle==0)return false;
        if(nativeHostActionStart(handle,actionHandle)!=0)return false;
        if(action==HOST_ACTION_GOOGLE_SIGN_IN||action==HOST_ACTION_PERMISSION||action==HOST_ACTION_INSTALL_UPDATE){if(pendingHostActionHandle!=0){nativeHostActionComplete(handle,actionHandle,1);return false;}pendingHostActionHandle=actionHandle;pendingHostAction=action;}
        boolean accepted=dispatchAndroidHostAction(action,payload);
        if(accepted&&action==HOST_ACTION_PERMISSION&&permissionCenter!=null&&permissionCenter.complete()){completePendingHostAction(HOST_ACTION_PERMISSION,true);return true;}
        if(!accepted||pendingHostActionHandle!=actionHandle)nativeHostActionComplete(handle,actionHandle,accepted?0:1);
        if(!accepted&&pendingHostActionHandle==actionHandle){pendingHostActionHandle=0;pendingHostAction=0;}
        return accepted;
    }
    private void completePendingHostAction(int action,boolean ok){
        if(pendingHostActionHandle==0||pendingHostAction!=action)return;long h=pendingHostActionHandle;pendingHostActionHandle=0;pendingHostAction=0;
        if(handle!=0)nativeHostActionComplete(handle,h,ok?0:1);
    }
    private void advancePermissionHostAction(){
        if(pendingHostAction!=HOST_ACTION_PERMISSION||permissionCenter==null)return;
        if(permissionCenter.missingRuntime().length>0){completePendingHostAction(HOST_ACTION_PERMISSION,false);return;}
        if(permissionCenter.complete()){completePendingHostAction(HOST_ACTION_PERMISSION,true);return;}
        if(!permissionCenter.requestNextSpecial())completePendingHostAction(HOST_ACTION_PERMISSION,permissionCenter.complete());
    }

    private long hostActionCapability(int action){
        switch(action){
            case HOST_ACTION_GOOGLE_SIGN_IN:return 1L<<0;
            case HOST_ACTION_OPEN_URL:return 1L<<1;
            case HOST_ACTION_PERMISSION:return 1L<<2;
            case HOST_ACTION_SETTINGS:return 1L<<3;
            case HOST_ACTION_INSTALL_UPDATE:return 1L<<4;
            case HOST_ACTION_ENTER:
            case HOST_ACTION_HOME:return 1L<<5;
            default:return 0;
        }
    }
    private boolean dispatchAndroidHostAction(int action,String payload){
        if(destroyed)return false;
        try{
            switch(action){
                case HOST_ACTION_GOOGLE_SIGN_IN:if(identityBusy||identityUnlocked||identityClient==null)return false;startIdentitySignIn();return true;
                case HOST_ACTION_OPEN_URL:
                    if(payload==null)return false;
                    Uri uri=Uri.parse(payload);
                    String scheme=uri.getScheme();
                    if(!"https".equalsIgnoreCase(scheme))return false;
                    startActivity(new Intent(Intent.ACTION_VIEW,uri));return true;
                case HOST_ACTION_PERMISSION:
                    if(permissionCenter==null)return false;
                    String[] missing=permissionCenter.missingRuntime();
                    if(missing.length>0){requestPermissions(missing,PostlainPermissionCenter.RUNTIME_REQUEST);return true;}
                    if(permissionCenter.complete())return true;
                    return permissionCenter.requestNextSpecial();
                case HOST_ACTION_SETTINGS:startActivity(new Intent(Settings.ACTION_SETTINGS));return true;
                case HOST_ACTION_INSTALL_UPDATE:if(productUpdates==null)return false;installProductUpdate();return true;
                case HOST_ACTION_ENTER:
                case HOST_ACTION_HOME:return handle!=0;
                default:return false;
            }
        }catch(RuntimeException ex){Log.w(TAG,"host action "+action+" unavailable",ex);return false;}
    }

    private boolean waitingInstallPermission,installPending;
    private void checkForProductUpdate(boolean automatic){
        if(productUpdates==null||destroyed)return;
        productUpdates.checkAndInstall(false,(available,reason)->{
            if(destroyed||isFinishing())return;
            if(!available){
                Log.i(TAG,"product update: "+reason);
                if(!automatic)Toast.makeText(this,"up to date".equals(reason)?"Up to date":"Cannot verify update right now",Toast.LENGTH_LONG).show();
                return;
            }
            if(!resumed)return;
            new AlertDialog.Builder(this).setTitle(odyssey.tr("POSTLAIN update"))
                    .setMessage("A verified POSTLAIN update is ready.")
                    .setPositiveButton("Update",(d,w)->installProductUpdate())
                    .setNegativeButton("Later",null).show();
        });
    }
    private void installProductUpdate(){
        if(productUpdates==null||destroyed||installPending)return;
        if(!getPackageManager().canRequestPackageInstalls()){
            try{
                waitingInstallPermission=true;
                startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+getPackageName())));
            }catch(RuntimeException ex){
                waitingInstallPermission=false;
                Toast.makeText(this,"Install permission unavailable",Toast.LENGTH_LONG).show();
            }
            return;
        }
        installPending=true;
        Toast.makeText(this,"Downloading verified update…",Toast.LENGTH_SHORT).show();
        productUpdates.checkAndInstall(true,(ok,reason)->{
            installPending=false;
            if(destroyed)return;
            if(!ok)Toast.makeText(this,"Update unavailable. Your current version is unchanged.",Toast.LENGTH_LONG).show();
            completePendingHostAction(HOST_ACTION_INSTALL_UPDATE,ok);
            if(!ok)Log.w(TAG,"product update failed: "+reason);
            else Log.i(TAG,"verified product update handed to Android installer");
        });
    }

    /** Explicit Product update/module entrypoint. Never called by permission bootstrap. */
    void installSignedArtifact(String artifactId,long currentVersion,long platformAbi,DistributionCoordinator.Result result){
        if(distribution==null)throw new IllegalStateException("distribution unavailable");
        distribution.install(artifactId,currentVersion,platformAbi,result);
    }


    // Startup is a signed APK asset: no network, catalog or downloaded code at boot.
    private String bundledStartup() throws java.io.IOException {
        try(java.io.InputStream in=getAssets().open("postlain_startup.json");
            java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream()){
            byte[] buf=new byte[4096];int n;
            while((n=in.read(buf))!=-1){if(out.size()+n>65536)throw new java.io.IOException("Startup asset oversized");out.write(buf,0,n);}
            return new String(out.toByteArray(),java.nio.charset.StandardCharsets.UTF_8);
        }
    }
    private void createSession(){
        if(!nativeLoaded||handle!=0||destroyed||nativeSessionCreating)return;
        nativeSessionCreating=true;
        try{
        boolean first=!identityUnlocked;
        int[] error=new int[2];
        String startupModule=bundledStartup();
        resetDisplay();
        handle=nativeCreate(renderW,renderH,first,getPreferences(MODE_PRIVATE).getBoolean("high_contrast",false),
                getPreferences(MODE_PRIVATE).getString("library",null),startupModule,error);
        if(handle==0){fail("bootstrap stage "+error[0],error[1]);return;}
        if(nativePalette(handle,studio.palette())!=0){fail("restore appearance",1);return;}
        BitmapFactory.Options options=new BitmapFactory.Options();
        options.inScaled=false;
        Bitmap startupIcon=BitmapFactory.decodeResource(getResources(),R.drawable.postlain_appicon,options);
        if(startupIcon!=null){
            try{
                int iw=startupIcon.getWidth(),ih=startupIcon.getHeight();
                if(iw>0&&ih>0&&iw<=1024&&ih<=1024){
                    int[] pixels=new int[iw*ih];startupIcon.getPixels(pixels,0,iw,0,0,iw,ih);
                    // Clear corner-connected near-white/opaque square background for clean alpha blending over the wave.
                    boolean[] seen=new boolean[iw*ih];
                    int[] q=new int[iw*ih];int qh=0,qt=0;
                    int[] corners={0,iw-1,(ih-1)*iw,ih*iw-1};
                    for(int c:corners){
                        int p=pixels[c],a=(p>>>24)&255,r=(p>>>16)&255,g=(p>>>8)&255,b=p&255;
                        if(a>240&&r>230&&g>230&&b>230&&!seen[c]){seen[c]=true;q[qt++]=c;}
                    }
                    while(qh<qt){
                        int idx=q[qh++];pixels[idx]=0;
                        int cx=idx%iw,cy=idx/iw;
                        int[] nx={cx-1,cx+1,cx,cx};int[] ny={cy,cy,cy-1,cy+1};
                        for(int k=0;k<4;k++){
                            if(nx[k]<0||ny[k]<0||nx[k]>=iw||ny[k]>=ih)continue;
                            int ni=ny[k]*iw+nx[k];if(seen[ni])continue;
                            int p=pixels[ni],a=(p>>>24)&255,r=(p>>>16)&255,g=(p>>>8)&255,b=p&255;
                            if(a>200&&r>225&&g>225&&b>225){seen[ni]=true;q[qt++]=ni;}
                        }
                    }
                    int iconStatus=nativeStartupIcon(handle,pixels,iw,ih);
                    if(iconStatus!=0){fail("startup icon",iconStatus);return;}
                }
            }finally{startupIcon.recycle();}
        }
        int fs=nativeFont(handle,createFont());
        if(fs!=0){fail("font",fs);return;}
        int[] unicodeCodepoints=vietnameseCodepoints();
        fs=nativeUnicodeFont(handle,unicodeCodepoints,createUnicodeFont(unicodeCodepoints),48,80,8);
        if(fs!=0){fail("unicode font",fs);return;}
        int ms=nativeSetMode(handle,getPreferences(MODE_PRIVATE).getInt("mode",1));
        if(ms!=0){fail("mode",ms);return;}
        String a11y=getPreferences(MODE_PRIVATE).getString("a11y",null);
        if(a11y!=null){
            int as=nativeSetAccessibility(handle,a11y);
            if(as!=0)Log.w(TAG,"stored accessibility ignored: "+as);
        }
        int tipStatus=nativeSetTipSeen(handle,getPreferences(MODE_PRIVATE).getInt("tip_seen",0));
        if(tipStatus!=0)Log.w(TAG,"stored discovery state ignored: "+tipStatus);
        nativeOverlayCapability(handle,canGamingOverlay());
        nativeNotificationCapability(handle,Build.VERSION.SDK_INT<33||canNotify());
        for(InstalledAppStore.Entry e:InstalledAppStore.load(this))nativeInstalledAdd(handle,e.pkg,e.label);
        String lastApp=getPreferences(MODE_PRIVATE).getString("last_app",null);
        if(lastApp!=null)nativeAppOpened(handle,lastApp);
        nativeRecentFile(handle,getPreferences(MODE_PRIVATE).getBoolean("recent_file",false));
        refreshShelf();
        if(identityUnlocked){
            int verified=nativeIdentityProfile(handle,startupProfileName,startupProfileId);
            if(verified==0)verified=nativeIdentityVerified(handle);
            if(verified==0&&resizeRoute!=0)verified=nativeRestoreRoute(handle,resizeRoute);
            if(verified!=0){fail("restore native identity",verified);return;}
        }
        resizeRoute=0;
        applyOrientation();

        if(nativeLibraryRejected(handle)){
            SharedPreferences prefs=getPreferences(MODE_PRIVATE);
            if(!prefs.contains("library_backup"))prefs.edit().putString("library_backup",prefs.getString("library","")).apply();
            Toast.makeText(this,nativeRecoveryMessage(5,1),Toast.LENGTH_LONG).show();
        }
        }catch(Throwable bootstrapFailure){
            Log.e(TAG,"Product session bootstrap failed",bootstrapFailure);
            long bad=handle;handle=0;
            if(bad!=0){try{nativeDestroy(bad);}catch(Throwable cleanupFailure){Log.e(TAG,"native cleanup after bootstrap failure",cleanupFailure);}}
            faulted=true;hasPresentedFrame=false;healthyFrames=0;stopFrames();
        }finally{
            nativeSessionCreating=false;

        }
    }
    private void startForSurfaceIfReady(){
        if(!nativeLoaded||!surfaceReady||surface==null||destroyed||faulted)return;
        Surface actual=surface.getHolder().getSurface();
        if(actual==null||!actual.isValid()||surfaceW<=0||surfaceH<=0)return;
        try{
            if(handle==0)createSession();
            if(handle==0||attached||faulted)return;
            int st=nativeSurface(handle,actual,renderW,renderH,++generation);
            if(st!=0){fail("surface attach",st);return;}
            attached=true;
            if(resumed){
                st=nativeForeground(handle);
                if(st!=0){fail("foreground",st);return;}
            }
            // A successful unlockAndPost alone does not prove there is UI content.
            lastFrameTime=System.nanoTime();
            final int firstFrame=nativeFrame(handle,lastFrameTime);
            if(firstFrame!=0){fail("first visible frame",firstFrame);return;}
            if(!startupChimePlayed){startupChimePlayed=true;playChime();}
            hasPresentedFrame=true;
            Log.i(TAG,"FOUNDATION_STARTUP_HANDOFF bundled=true");
            wakeFrames();
        }catch(Throwable startupFailure){
            // Java/JNI exceptions must never tear down the launcher process during bootstrap.
            // Native fatal signals are handled separately by Android tombstones and the CD launch gate.
            Log.e(TAG,"startup boundary rejected bootstrap",startupFailure);
            faulted=true;hasPresentedFrame=false;healthyFrames=0;stopFrames();
        }
    }

    private void restartForDimensions(int w,int h){
        stopFrames();
        resizeRoute=handle!=0&&identityUnlocked&&!faulted?nativeCurrentRoute(handle):0;
        if(handle!=0){
            int st=nativeSurfaceLost(handle);
            if(st!=0){fail("surface detach for resize",st);return;}
            attached=false;
        }
        if(handle!=0){
            int st=nativeDestroy(handle);
            if(st!=0){fail("destroy for resize",st);return;}
            handle=0;
        }
        // Bound raster work while keeping aspect/input mapping intact. SurfaceFlinger scales the buffer.
        final double scale=Math.min(1.0,Math.min(4096.0/Math.max(w,h),Math.sqrt(3200000.0/((double)w*h))));
        renderW=Math.max(1,(int)Math.round(w*scale));
        renderH=Math.max(1,(int)Math.round(h*scale));
        hasPresentedFrame=false;
        faulted=false;
        startForSurfaceIfReady();
    }

    private void wakeFrames(){
        animateUntil=System.nanoTime()+400_000_000L;
        scheduleFrame();
    }
    private void scheduleFrame(){
        if(resumed&&attached&&handle!=0&&!framePending&&!destroyed&&!faulted){
            framePending=true; Choreographer.getInstance().postFrameCallback(this);
        }
    }
    private void stopFrames(){
        if(framePending)Choreographer.getInstance().removeFrameCallback(this);
        framePending=false;
    }
    private static int componentFor(String where){
        if(where.startsWith("bootstrap"))return 0;
        if(where.startsWith("surface")||where.contains("foreground")||where.contains("background"))return 2;
        if(where.contains("frame"))return 3;
        if(where.equals("touch")||where.equals("key"))return 4;
        return 1;
    }
    // Bounded recovery policy lives in native RecoveryManager; Java only executes its decision.
    private void fail(String where,int status){
        resetDisplay();
        faulted=true;
        hasPresentedFrame=false;
        healthyFrames=0;
        stopFrames();
        Log.e(TAG,where+" status "+status);
        int component=componentFor(where);
        int action=nativeLoaded?nativeRecover(component,status):3;
        // Never replace the startup splash with recovery/debug UI. A bounded retry is silent.
        if(action==0&&!destroyed&&surfaceW>0&&surfaceH>0){
            mainHandler.post(()->{if(!destroyed)restartForDimensions(surfaceW,surfaceH);});
            return;
        }
        Log.e(TAG,"runtime stopped component="+component+" action="+action);
    }
    private void handleProductAction(){
        displayed=-1;
        if(handle==0)return;
        wakeFrames();
        int mode=nativeMode(handle);
        if(getPreferences(MODE_PRIVATE).getInt("mode",1)!=mode){
            getPreferences(MODE_PRIVATE).edit().putInt("mode",mode).apply();
            applyOrientation();
        }
        String a11y=nativeAccessibility(handle);
        if(a11y!=null&&!a11y.equals(getPreferences(MODE_PRIVATE).getString("a11y",null)))
            getPreferences(MODE_PRIVATE).edit().putString("a11y",a11y).apply();
        if(nativeTakeHaptic(handle))pulse();
        int tipSeen=nativeTipSeen(handle);
        if(getPreferences(MODE_PRIVATE).getInt("tip_seen",0)!=tipSeen)
            getPreferences(MODE_PRIVATE).edit().putInt("tip_seen",tipSeen).apply();
        boolean contrast=nativeHighContrast(handle);
        if(getPreferences(MODE_PRIVATE).getBoolean("high_contrast",false)!=contrast)
            getPreferences(MODE_PRIVATE).edit().putBoolean("high_contrast",contrast).apply();
        String library=nativeTakeLibrary(handle);
        if(library!=null)getPreferences(MODE_PRIVATE).edit().putString("library",library).apply();
        int hostAction=nativeTakeHostAction(handle);
        if(hostAction!=0){
            String payload=nativeTakeHostActionPayload(handle);
            if(!dispatchHostAction(hostAction,payload)&&hostAction==HOST_ACTION_OPEN_URL)
                Toast.makeText(this,"Không thể mở liên kết",Toast.LENGTH_SHORT).show();
            return;
        }
        syncWorkspace();
        int command=nativeTakeCommand(handle);
        if(command==21){if(identityUnlocked)studio.show();return;}
        if(command==18){gameOptions(nativeTakeLaunchPackage(handle));return;}
        if(command==19){editHome();return;}
        if(command==20){searchGames();return;}
        if(command==8){dispatchHostAction(HOST_ACTION_GOOGLE_SIGN_IN,null);return;}
        if(command==9){refreshIdentityLease();return;}
        if(command==10){beginIdentityTransfer();return;}
        if(command==11){receiveIdentityTransfer();return;}
        if(command==12){signOutIdentity();return;}
        if(command==16){
            new AlertDialog.Builder(this).setTitle("POSTLAIN ID")
                .setMessage((startupProfileName.isEmpty()?"":"@"+startupProfileName+"\n\n")+startupProfileId)
                .setPositiveButton(odyssey.tr("Close"),null).setNegativeButton(l("Friends","Bạn bè"),(d,w)->friends()).setNeutralButton(l("Refresh","Làm mới"),(d,w)->refreshProfile()).show();
            return;
        }
        if(command==17){
            new AlertDialog.Builder(this).setTitle("POSTLAIN Launcher "+BuildConfig.VERSION_NAME)
                .setItems(new String[]{l("Check for updates","Kiểm tra cập nhật"),l("Check module updates","Cập nhật mô-đun"),odyssey.tr("Default launcher"),l("System settings","Cài đặt hệ thống")},(d,w)->{
                    if(destroyed||handle==0)return;
                    if(w==0){checkForProductUpdate(false);return;}
                    if(w==1){
                        moduleUpdates.check(nativePlatformAbi(handle));
                        Toast.makeText(this,"Checking modules",Toast.LENGTH_SHORT).show();
                        return;
                    }
                    try{startActivity(new Intent(w==2?Settings.ACTION_HOME_SETTINGS:Settings.ACTION_SETTINGS));}
                    catch(RuntimeException missing){Toast.makeText(this,"Settings unavailable",Toast.LENGTH_SHORT).show();}
                }).setNegativeButton(odyssey.tr("Close"),null).show();
            return;
        }
        if(command==14){requestGamingOverlay();return;}
        if(command==13||command==15){showApps(command==13);return;}
        if(command==7){
            String pkg=nativeTakeLaunchPackage(handle);
            if(pkg!=null&&launchInstalledPackage(pkg)){
                recordGame(pkg);
            }else Toast.makeText(this,"Game is not launchable",Toast.LENGTH_SHORT).show();
            return;
        }
        try{
            if(command==3){
                String target=nativeTakeOpenUri(handle);
                if(target!=null)openContent(Uri.parse(target));
                return;
            }
            if(command==4){
                if(nativeCurrentRoute(handle)!=2){discover(false);return;}
                EditText input=new EditText(this);
                input.setSingleLine(true);input.setHint("Search Library, settings and actions");
                new AlertDialog.Builder(this).setTitle(odyssey.tr("Search POSTLAIN")).setView(input).setNeutralButton(odyssey.tr("Apps"),(d,w)->showApps(false))
                    .setPositiveButton(odyssey.tr("Search"),(d,w)->{
                        if(handle==0)return;
                        int st=nativeSearch(handle,input.getText().toString());
                        if(st!=0)Toast.makeText(this,"Shorten your search",Toast.LENGTH_SHORT).show();else handleProductAction();
                    }).setNegativeButton(odyssey.tr("Cancel"),null).show();
                return;
            }
            if(command==6){
                showGamingOverlay();
                return;
            }
            if(command==5){
                if(canNotify())Toast.makeText(this,"POSTLAIN notifications are enabled",Toast.LENGTH_SHORT).show();
                else requestNotifications();
                return;
            }
            if(command==1){
                chooseContent();
            }else if(command==2)dispatchHostAction(HOST_ACTION_SETTINGS,null);
        }catch(RuntimeException ex){Toast.makeText(this,"No compatible Android service",Toast.LENGTH_SHORT).show();}
    }
    @Override public void onRequestPermissionsResult(int request,String[] permissions,int[] results){
        super.onRequestPermissionsResult(request,permissions,results);
        if(request==NOTIFICATION_PERMISSION_REQUEST&&handle!=0){
            nativeNotificationCapability(handle,canNotify());wakeFrames();
        }
        if(request==PostlainPermissionCenter.RUNTIME_REQUEST)advancePermissionHostAction();
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(request>=Studio.PICK&&request<=Studio.PICK+2){
            if(identityUnlocked&&result==RESULT_OK&&data!=null){
                if(request==Studio.PICK)studio.playlist(data);else studio.result(request,data.getData());
            }
            return;
        }
        if(request==REQUEST_MEDIA_PROJECTION){
            if(result==RESULT_OK&&data!=null){OverlayCaptureService.startSingleShot(this,result,data);}
            return;
        }
        if(request==71||request==72){widgetResult(request,result);return;}
        if(request==PostlainPermissionCenter.SPECIAL_REQUEST){advancePermissionHostAction();return;}
        if(request==REQUEST_LAUNCHERDATA_TREE){
            if(result!=RESULT_OK||data==null||data.getData()==null)return;
            Uri tree=data.getData();
            int flags=data.getFlags()&(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
            try{getContentResolver().takePersistableUriPermission(tree,flags);getPreferences(MODE_PRIVATE).edit().putString(PREF_LAUNCHERDATA_TREE,tree.toString()).apply();}
            catch(RuntimeException ex){Toast.makeText(this,"launcherdata access failed",Toast.LENGTH_SHORT).show();}
            return;
        }
        if((request!=41&&request!=42)||result!=RESULT_OK||data==null||!identityUnlocked)return;
        Uri uri=data.getData();
        if(uri==null||!"content".equals(uri.getScheme()))return;
        if(handle==0)return;
        try{
            getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);
        }catch(RuntimeException ex){
            Toast.makeText(this,"This source cannot keep read access",Toast.LENGTH_SHORT).show();
            return;
        }
        if(request==42){addFolder(uri);return;}
        int st;
        try{st=nativeLibraryAdd(handle,uri.toString(),displayName(uri),getContentResolver().getType(uri),true);}
        catch(RuntimeException e){Toast.makeText(this,"File unavailable",Toast.LENGTH_SHORT).show();return;}
        if(st==4)Toast.makeText(this,"Already in your Library",Toast.LENGTH_SHORT).show();
        else if(st!=0)Toast.makeText(this,"Could not add to Library ("+st+")",Toast.LENGTH_SHORT).show();
        handleProductAction();
    }

    private void applyFullscreen(){
        final android.view.Window window=getWindow();
        if(window==null)return;
        final View decor=window.getDecorView();
        if(decor==null)return;
        if(Build.VERSION.SDK_INT>=30){
            window.setDecorFitsSystemWindows(false);
            final WindowInsetsController controller=decor.getWindowInsetsController();
            if(controller!=null){
                controller.hide(WindowInsets.Type.statusBars()|WindowInsets.Type.navigationBars());
                controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }else{
                // Decor may exist before attachment. Retry after it is attached instead of
                // asking PhoneWindow for an InsetsController with no DecorView backing it.
                decor.post(()->{
                    if(destroyed||getPreferences(MODE_PRIVATE).getInt("mode",1)!=1)return;
                    final WindowInsetsController attachedController=decor.getWindowInsetsController();
                    if(attachedController!=null){
                        attachedController.hide(WindowInsets.Type.statusBars()|WindowInsets.Type.navigationBars());
                        attachedController.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                    }
                });
            }
        }else{
            decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN|
                View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }
    // Personal is portrait; Console is sensor-landscape and immersive fullscreen.
    private void applyOrientation(){
        if(handle==0)return;
        final boolean console=nativeMode(handle)==1;
        setRequestedOrientation(console?ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE:ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        getWindow().setStatusBarColor(console?Color.TRANSPARENT:0xff090f1d);
        if(!console)getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN);
        if(console)applyFullscreen();
        else if(Build.VERSION.SDK_INT>=30){
            getWindow().setDecorFitsSystemWindows(true);
            WindowInsetsController bars=getWindow().getDecorView().getWindowInsetsController();
            if(bars!=null)bars.show(WindowInsets.Type.systemBars());
        }else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_VISIBLE);
    }
    private boolean canNotify(){
        return Build.VERSION.SDK_INT<33||checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS)==PackageManager.PERMISSION_GRANTED;
    }
    private void requestNotifications(){
        if(Build.VERSION.SDK_INT>=33&&!canNotify())requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS},NOTIFICATION_PERMISSION_REQUEST);
    }
    private boolean notifyLocal(int id,String title,String text){
        if(!canNotify()||id<=0||title==null||text==null)return false;
        NotificationManager nm=(NotificationManager)getSystemService(NOTIFICATION_SERVICE);if(nm==null)return false;
        if(Build.VERSION.SDK_INT>=26)nm.createNotificationChannel(new NotificationChannel(NOTIFICATION_CHANNEL,"POSTLAIN events",NotificationManager.IMPORTANCE_DEFAULT));
        Notification.Builder b=Build.VERSION.SDK_INT>=26?new Notification.Builder(this,NOTIFICATION_CHANNEL):new Notification.Builder(this);
        b.setSmallIcon(android.R.drawable.ic_dialog_info).setContentTitle(title).setContentText(text).setAutoCancel(true);
        nm.notify(id,b.build());return true;
    }
    // User-owned session. No accessibility service, foreground polling or game input capture.
    private FrameLayout gameRibbon;
    private boolean pendingOverlayPermission;
    private boolean overlayEnabled;
    private boolean ribbonOpen;
    private int ribbonX=-1,ribbonY=-1;
    private static final int REQUEST_MEDIA_PROJECTION=0x5061;
    private boolean canGamingOverlay(){return Settings.canDrawOverlays(this);}
    private void requestGamingOverlay(){
        if(canGamingOverlay()){showGamingOverlay();return;}
        new AlertDialog.Builder(this,R.style.OdysseyDialog).setTitle(odyssey.tr("Gaming Overlay"))
            .setMessage("Allow POSTLAIN to show a movable control over your game. Tap it for volume, brightness, DND, capture, live telemetry or Console. Close it to end the session.")
            .setPositiveButton("Open settings",(d,w)->{
                try{
                    pendingOverlayPermission=true;
                    startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,Uri.parse("package:"+getPackageName())));
                }catch(RuntimeException ex){
                    pendingOverlayPermission=false;
                    Toast.makeText(this,"Overlay settings unavailable",Toast.LENGTH_LONG).show();
                }
            }).setNegativeButton(odyssey.tr("Cancel"),null).show();
    }
    private void closeRibbon(){
        FrameLayout old=gameRibbon;
        gameRibbon=null;
        ribbonOpen=false;
        if(old!=null)try{getSystemService(WindowManager.class).removeViewImmediate(old);}catch(RuntimeException ignored){}
    }
    private void stopOverlay(){
        overlayEnabled=false;
        pendingOverlayPermission=false;
        closeRibbon();
        OverlayWindowService.stop(this);
        PostlainNotificationListener.clearAll();
    }
    private void showGamingOverlay(){
        if(!canGamingOverlay()){requestGamingOverlay();return;}
        overlayEnabled=true;
        OverlayWindowService.start(this);
    }
    private String gameStatus(){
        StringBuilder label=new StringBuilder("POSTLAIN");
        try{
            android.os.BatteryManager battery=getSystemService(android.os.BatteryManager.class);
            int charge=battery.getIntProperty(android.os.BatteryManager.BATTERY_PROPERTY_CAPACITY);
            if(charge>=0&&charge<=100)label.append("   ·   ").append(charge).append("%");
            android.os.PowerManager power=getSystemService(android.os.PowerManager.class);
            if(Build.VERSION.SDK_INT>=29&&power.getCurrentThermalStatus()>=android.os.PowerManager.THERMAL_STATUS_MODERATE)
                label.append("   ·   Warm");
            else if(power.isPowerSaveMode())label.append("   ·   Power saver");
            android.net.ConnectivityManager cm=getSystemService(android.net.ConnectivityManager.class);
            if(cm.getActiveNetwork()==null)label.append("   ·   Offline");
        }catch(RuntimeException ignored){}
        return label.toString();
    }
    private TextView ribbonButton(String name,String description,Runnable action){
        TextView v=new TextView(this);
        v.setText(name);v.setContentDescription(description);
        v.setGravity(Gravity.CENTER);v.setTextSize(15);v.setTextColor(Color.WHITE);
        v.setMinWidth(dp(46));v.setMinHeight(dp(48));
        v.setPadding(dp(6),0,dp(6),0);v.setFocusable(true);
        v.setOnFocusChangeListener((view,focused)->v.setTextColor(focused?0xff8deaff:Color.WHITE));
        v.setOnClickListener(view->action.run());
        return v;
    }
    private void adjustGameVolume(int step){
        try{
            android.media.AudioManager audio=getSystemService(android.media.AudioManager.class);
            audio.adjustStreamVolume(android.media.AudioManager.STREAM_MUSIC,step,android.media.AudioManager.FLAG_SHOW_UI);
        }catch(RuntimeException ex){Toast.makeText(this,"Volume is managed by Android",Toast.LENGTH_SHORT).show();}
    }
    private void returnFromGame(){
        closeRibbon();
        if(destroyed||!identityUnlocked||handle==0)return;
        try{
            // Only the in-process control requests a mode change. No external deep-link command.
            if(nativeSetMode(handle,1)!=0||nativeHome(handle)!=0)return;
            getPreferences(MODE_PRIVATE).edit().putInt("mode",1).apply();
            applyOrientation();
            startActivity(new Intent(this,PostlainActivity.class).setAction(Intent.ACTION_MAIN)
                .addCategory(Intent.CATEGORY_HOME).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK|Intent.FLAG_ACTIVITY_SINGLE_TOP));
            wakeFrames();
        }catch(RuntimeException ex){Toast.makeText(this,"Open POSTLAIN to return",Toast.LENGTH_SHORT).show();}
    }
    private void drawRibbon(boolean expanded){
        closeRibbon();
        if(!overlayEnabled||destroyed||!identityUnlocked||!canGamingOverlay())return;
        try{
            WindowManager wm=getSystemService(WindowManager.class);
            android.util.DisplayMetrics screen=getResources().getDisplayMetrics();
            int width=expanded?Math.min(dp(318),screen.widthPixels-dp(16)):dp(50);
            int height=expanded?dp(104):dp(50);
            int flags=WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL;
            if(!expanded)flags|=WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE;
            WindowManager.LayoutParams lp=new WindowManager.LayoutParams(width,height,
                WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,flags,PixelFormat.TRANSLUCENT);
            lp.gravity=Gravity.TOP|Gravity.LEFT;
            int maxX=Math.max(0,screen.widthPixels-width-dp(8)),maxY=Math.max(0,screen.heightPixels-height-dp(44));
            lp.x=ribbonX<0?maxX:Math.min(maxX,ribbonX);
            lp.y=Math.min(maxY,ribbonY<0?dp(56):ribbonY);
            FrameLayout root=new FrameLayout(this){
                private int stickKey;
    private long nextStick;
    @Override public boolean dispatchGenericMotionEvent(MotionEvent e){
        if(!e.isFromSource(InputDevice.SOURCE_JOYSTICK)||e.getActionMasked()!=MotionEvent.ACTION_MOVE||
           !resumed||faulted||!attached||handle==0||!identityUnlocked)return super.dispatchGenericMotionEvent(e);
        float x=e.getAxisValue(MotionEvent.AXIS_X),y=e.getAxisValue(MotionEvent.AXIS_Y);
        float level=Math.max(Math.abs(x),Math.abs(y));
        if(level<.33f){stickKey=0;return true;}
        if(level<.62f)return true;
        int key=Math.abs(x)>Math.abs(y)?(x>0?KeyEvent.KEYCODE_DPAD_RIGHT:KeyEvent.KEYCODE_DPAD_LEFT):
            (y>0?KeyEvent.KEYCODE_DPAD_DOWN:KeyEvent.KEYCODE_DPAD_UP);
        long event=e.getEventTime();
        if(key==stickKey&&event<nextStick)return true;
        nextStick=event+(stickKey==key?145:360);stickKey=key;
        nativeInputSource(handle,1,null);
        int status=nativeKey(handle,key,KeyEvent.ACTION_DOWN,event*1000000L);
        if(status==0)status=nativeKey(handle,key,KeyEvent.ACTION_UP,event*1000000L+1);
        if(status==0)handleProductAction();
        return true;
    }
    @Override public boolean dispatchKeyEvent(KeyEvent event){
                    int key=event.getKeyCode();
                    if(key==KeyEvent.KEYCODE_BACK||key==KeyEvent.KEYCODE_BUTTON_B){
                        if(event.getAction()==KeyEvent.ACTION_UP)drawRibbon(false);
                        return true;
                    }
                    return super.dispatchKeyEvent(event);
                }
            };
            android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable(
                android.graphics.drawable.GradientDrawable.Orientation.TL_BR,new int[]{0xfa293d77,0xfa10172a,0xfa412f73});
            bg.setCornerRadius(dp(25));bg.setStroke(dp(1),0x607ed9ff);root.setBackground(bg);
            android.widget.LinearLayout content=new android.widget.LinearLayout(this);
            content.setOrientation(android.widget.LinearLayout.VERTICAL);
            root.addView(content,new FrameLayout.LayoutParams(-1,-1));
            TextView drag=ribbonButton(expanded?gameStatus():"◈",expanded?"Collapse Gaming Overlay":"Open Gaming Overlay",()->drawRibbon(!expanded));
            if(expanded)drag.setContentDescription(drag.getText()+", collapse");
            drag.setTextSize(expanded?13:23);
            drag.setOnTouchListener(new View.OnTouchListener(){
                float x,y;int startX,startY;boolean moving;
                @Override public boolean onTouch(View view,MotionEvent e){
                    switch(e.getActionMasked()){
                        case MotionEvent.ACTION_DOWN:
                            x=e.getRawX();y=e.getRawY();startX=lp.x;startY=lp.y;moving=false;return true;
                        case MotionEvent.ACTION_MOVE:
                            int dx=(int)(e.getRawX()-x),dy=(int)(e.getRawY()-y);
                            if(!moving&&Math.abs(dx)+Math.abs(dy)<dp(6))return true;
                            moving=true;
                            lp.x=ribbonX=Math.max(0,Math.min(maxX,startX+dx));
                            lp.y=ribbonY=Math.max(0,Math.min(maxY,startY+dy));
                            try{wm.updateViewLayout(root,lp);}catch(RuntimeException ex){stopOverlay();}
                            return true;
                        case MotionEvent.ACTION_UP:if(!moving)view.performClick();return true;
                        default:return true;
                    }
                }
            });
            content.addView(drag,new android.widget.LinearLayout.LayoutParams(-1,expanded?dp(48):-1));
            if(expanded){
                android.widget.LinearLayout row=new android.widget.LinearLayout(this);
                row.setGravity(Gravity.CENTER);content.addView(row);
                row.addView(ribbonButton("−","Volume down",()->adjustGameVolume(-1)));
                row.addView(ribbonButton("+","Volume up",()->adjustGameVolume(1)));
                row.addView(ribbonButton("Console","Return to Console",this::returnFromGame));
                row.addView(ribbonButton("Hide","Collapse controls",()->drawRibbon(false)));
                row.addView(ribbonButton("×","End overlay session",this::stopOverlay));
            }
            wm.addView(root,lp);gameRibbon=root;ribbonOpen=expanded;
            if(expanded)drag.requestFocus();
            if(android.animation.ValueAnimator.areAnimatorsEnabled()){
                root.setScaleX(.88f);root.setScaleY(.9f);root.setAlpha(.25f);
                root.animate().alpha(1f).scaleX(1f).scaleY(1f).setDuration(180).start();
            }
        }catch(RuntimeException unavailable){
            stopOverlay();
            Toast.makeText(this,"Android could not show Gaming Overlay",Toast.LENGTH_SHORT).show();
        }
    }
    private void pulse(){
        // Haptics are optional. Respect system settings and never interrupt the action.
        if(surface==null||!surface.isAttachedToWindow())return;
        try{surface.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);}
        catch(RuntimeException unavailable){Log.w(TAG,"Haptic feedback unavailable");}
    }
    private int lastGamepadId=-1;
    private AudioTrack chime;
    // Locally synthesized signature chime; any input stops it (boot skip).
    private void playChime(){
        short[] pcm=nativeStartupChime(handle);
        if(pcm==null||pcm.length==0)return;
        AudioTrack track=new AudioTrack.Builder()
                .setAudioAttributes(new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_ASSISTANCE_SONIFICATION)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build())
                .setAudioFormat(new AudioFormat.Builder()
                        .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                        .setSampleRate(48000)
                        .setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
                .setBufferSizeInBytes(pcm.length*2)
                .setTransferMode(AudioTrack.MODE_STATIC).build();
        if(track.write(pcm,0,pcm.length)!=pcm.length){track.release();return;}
        chime=track;
        track.play();
        new Handler(getMainLooper()).postDelayed(()->{if(chime==track)stopChime();},2000);
    }
    private void stopChime(){
        if(chime==null)return;
        try{chime.stop();}catch(IllegalStateException ex){Log.w(TAG,"chime stop: "+ex.getMessage());}
        chime.release();
        chime=null;
    }

    private boolean hasAllFilesAccess(){return Build.VERSION.SDK_INT<30||Environment.isExternalStorageManager();}
    private void requestAllFilesAccess(){
        if(hasAllFilesAccess())return;
        try{startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,Uri.parse("package:"+getPackageName())));}
        catch(RuntimeException ex){try{startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));}catch(RuntimeException ignored){requestLauncherdataTree();}}
    }
    private void ensureLauncherdataAccess(){
        if(hasAllFilesAccess())return;
        requestAllFilesAccess();
    }
    private void requestLauncherdataTree(){
        Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_WRITE_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION|Intent.FLAG_GRANT_PREFIX_URI_PERMISSION);
        startActivityForResult(i,REQUEST_LAUNCHERDATA_TREE);
    }
    private Uri launcherdataTree(){
        String s=getPreferences(MODE_PRIVATE).getString(PREF_LAUNCHERDATA_TREE,null);
        if(s==null||s.isEmpty())return null;
        try{return Uri.parse(s);}catch(Exception e){return null;}
    }
    private final ExecutorService pickerIo=Executors.newSingleThreadExecutor();
    private AlertDialog drawer;
    private int pickerGeneration,folderGeneration;
    private native int nativeHome(long h);
    private native int nativeUnpin(long h,String pkg);

    @Override protected void onNewIntent(Intent intent){
        super.onNewIntent(intent);
        if(!Intent.ACTION_MAIN.equals(intent.getAction())||!intent.hasCategory(Intent.CATEGORY_HOME))return;
        closePanels();studio.close();
        ++pickerGeneration;
        if(drawer!=null)drawer.dismiss();
        if(identityUnlocked&&handle!=0&&!faulted&&nativeCurrentRoute(handle)!=0){
            if(nativeHome(handle)==0)wakeFrames();
        }
    }

    private void chooseContent(){
        new AlertDialog.Builder(this).setTitle(odyssey.tr("Add to Library"))
            .setItems(new String[]{l("File","Chọn tệp"),l("Files in a folder","Thêm thư mục")},(d,which)->{
                Intent pick=new Intent(which==0?Intent.ACTION_OPEN_DOCUMENT:Intent.ACTION_OPEN_DOCUMENT_TREE);
                if(which==0){pick.setType("*/*");pick.addCategory(Intent.CATEGORY_OPENABLE);}
                pick.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
                try{startActivityForResult(pick,which==0?41:42);}
                catch(RuntimeException e){Toast.makeText(this,"File picker unavailable",Toast.LENGTH_SHORT).show();}
            }).show();
    }

    private void addFolder(Uri tree){
        if(!android.provider.DocumentsContract.isTreeUri(tree))return;
        final int request=++folderGeneration;
        pickerIo.execute(()->{
            java.util.ArrayList<String[]> files=new java.util.ArrayList<>();
            boolean more=false;
            try{
                Uri children=android.provider.DocumentsContract.buildChildDocumentsUriUsingTree(tree,
                    android.provider.DocumentsContract.getTreeDocumentId(tree));
                String[] columns={android.provider.DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                    android.provider.DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                    android.provider.DocumentsContract.Document.COLUMN_MIME_TYPE};
                try(Cursor c=getContentResolver().query(children,columns,null,null,null)){
                    if(c==null)throw new IllegalStateException();
                    while(c.moveToNext()){
                        if(Thread.currentThread().isInterrupted())return;
                        if(c.isNull(0)||c.isNull(1)||android.provider.DocumentsContract.Document.MIME_TYPE_DIR.equals(c.getString(2)))continue;
                        if(files.size()==256){more=true;break;}
                        Uri file=android.provider.DocumentsContract.buildDocumentUriUsingTree(tree,c.getString(0));
                        files.add(new String[]{file.toString(),c.getString(1),c.getString(2)});
                    }
                }
            }catch(RuntimeException error){
                mainHandler.post(()->{if(!destroyed)Toast.makeText(this,"Folder unavailable",Toast.LENGTH_SHORT).show();});
                return;
            }
            final boolean limited=more;
            mainHandler.post(()->{
                if(destroyed||request!=folderGeneration||handle==0||!identityUnlocked)return;
                int added=0;
                for(String[] item:files)
                    if(nativeLibraryAdd(handle,item[0],item[1],item[2],false)==0)added++;
                if(added>0){
                    int status=nativeRefreshLibrary(handle);
                    handleProductAction();
                    if(status!=0)fail("refresh library",status);
                }
                String message=added+" added · "+(files.size()-added)+" skipped"+(limited?" · first 256 files only":"");
                Toast.makeText(this,message,Toast.LENGTH_LONG).show();
            });
        });
    }

    private final String homeKey="home_apps_v1";
    private android.widget.LinearLayout workspace;
    private android.appwidget.AppWidgetHost widgets;
    private boolean listening;
    private int dp(float value){return Math.round(value*getResources().getDisplayMetrics().density);}
    private native int nativeGameSearch(long handle,String query);
    private native String[] nativeFileIndex(long h);
    private native int nativeDestination(long h,int route);
    private Discovery discovery;
    private AlertDialog social;
    private int socialGeneration;
    private boolean vi(){return "vi".equals(getResources().getConfiguration().getLocales().get(0).getLanguage());}
    private String l(String en,String vn){return vi()?vn:en;}
    private void toastLocal(String en,String vn){Toast.makeText(this,l(en,vn),Toast.LENGTH_SHORT).show();}
    private void closePanels(){
        ++socialGeneration;
        if(social!=null){social.dismiss();social=null;}
        if(discovery!=null){discovery.close();discovery=null;}
    }
    private void destination(int route){
        if(handle!=0&&identityUnlocked&&nativeDestination(handle,route)==0)handleProductAction();
    }
    private void searchGames(){discover(true);}
    private void discover(boolean games){
        if(!identityUnlocked||handle==0||destroyed)return;
        closePanels();
        final Discovery panel=new Discovery(this,vi(),games);
        discovery=panel;
        final String actions=l("Actions","Thao tác");
        final java.util.HashSet<String> pinned=new java.util.HashSet<>();
        for(InstalledAppStore.Entry app:InstalledAppStore.load(this)){
            pinned.add(app.pkg);
            panel.add(app.label,"Android",app.pkg,"games game trò chơi",()->openFavorite(app.pkg));
        }
        String[] files=nativeFileIndex(handle);
        if(files!=null)for(int i=0;i+4<files.length;i+=5){
            boolean game="game".equals(files[i+4]);
            if(games&&!game)continue;
            Uri uri=Uri.parse(files[i+1]);
            String type=files[i+3],platform=files[i+2];
            String kind=game?(platform.isEmpty()?l("Game files","Tệp game"):platform):
                type.startsWith("video/")?"Video":type.startsWith("audio/")?l("Music","Nhạc"):
                type.startsWith("image/")?l("Images","Ảnh"):l("Files","Tệp");
            panel.add(files[i],kind,"",type,()->openContent(uri));
        }
        panel.add(l("Game library","Thư viện game"),actions,"","gaming library",()->destination(6));
        panel.add(l("Add file or folder","Thêm tệp hoặc thư mục"),actions,"","import games",this::chooseContent);
        panel.add(l("Manage games","Quản lý trò chơi"),actions,"","pin ghim",()->showApps(true));
        panel.add(l("Friends","Bạn bè"),actions,"","community postlain id",this::friends);
        panel.add(l("Gaming Overlay","Thanh công cụ trò chơi"),actions,"","ribbon",this::requestGamingOverlay);
        if(games){
            panel.add(l("Filter Game Hub","Lọc kho trò chơi"),actions,"","search",()->{
                EditText q=new EditText(this);q.setSingleLine();q.setHint(l("Title or system","Tên hoặc hệ máy"));
                new AlertDialog.Builder(this).setTitle(odyssey.tr("Search games")).setView(q)
                    .setPositiveButton(odyssey.tr("Search"),(d,i)->{
                        if(handle!=0&&identityUnlocked&&nativeGameSearch(handle,q.getText().toString().trim())==0)handleProductAction();
                    }).setNegativeButton(odyssey.tr("Cancel"),null).show();
            });
        }
        if(!games){
            panel.add(l("Settings","Cài đặt"),actions,"","settings display mode",()->destination(5));
            panel.add(l("File library","Thư viện tệp"),actions,"","files",()->destination(2));
            panel.add(l("Device information","Thông tin thiết bị"),actions,"","technology",()->destination(3));
            panel.add(l("Notifications","Thông báo"),actions,"","inbox",()->destination(8));
            panel.add(l("Edit Home","Sửa màn hình chính"),actions,"","widget folder",this::editHome);
            panel.add(l("Check for updates","Kiểm tra cập nhật"),actions,"","apk",()->checkForProductUpdate(false));
            panel.add(l("All applications","Tất cả ứng dụng"),actions,"","apps",()->showApps(false));
            studio.index(panel);
        }
        panel.show();
        if(games)return;
        pickerIo.execute(()->{
            java.util.TreeMap<String,String> apps=new java.util.TreeMap<>();
            try{
                PackageManager pm=getPackageManager();
                for(ResolveInfo ri:pm.queryIntentActivities(new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER),0)){
                    if(ri.activityInfo==null||!ri.activityInfo.exported)continue;
                    String pkg=ri.activityInfo.packageName;
                    if(!pinned.contains(pkg)&&!getPackageName().equals(pkg))apps.put(pkg,String.valueOf(ri.loadLabel(pm)));
                }
            }catch(RuntimeException ignored){}
            mainHandler.post(()->{
                if(discovery!=panel||!panel.visible()||!identityUnlocked||destroyed)return;
                java.util.ArrayList<String> keys=new java.util.ArrayList<>(apps.keySet());
                java.text.Collator order=java.text.Collator.getInstance();
                keys.sort((a,b)->order.compare(apps.get(a),apps.get(b)));
                for(String pkg:keys)panel.add(apps.get(pkg),l("Apps","Ứng dụng"),pkg,"",()->openFavorite(pkg));
                panel.update();
            });
        });
    }
    private void friends(){friendRequest("list","");}
    private void friendRequest(String action,String value){
        if(!identityUnlocked||identityClient==null||destroyed)return;
        final String subject=startupProfileId;
        final int generation=++socialGeneration;
        if(social!=null)social.dismiss();
        social=new AlertDialog.Builder(this).setTitle(l("Friends","Bạn bè"))
            .setMessage(l("Connecting to POSTLAIN ID…","Đang kết nối POSTLAIN ID…"))
            .setNegativeButton(odyssey.tr("Cancel"),(d,i)->++socialGeneration)
            .setOnCancelListener(d->++socialGeneration).show();
        identityClient.contacts(subject,action,value,new PostlainNativeIdentityClient.Result(){
            private boolean ready(){
                if(destroyed||!identityUnlocked||generation!=socialGeneration||!subject.equals(startupProfileId))return false;
                if(social!=null)social.dismiss();
                return true;
            }
            public void success(String response){
                if(!ready())return;
                try{
                    org.json.JSONObject json=new org.json.JSONObject(response);
                    if("invite".equals(action)){
                        String code=json.getString("code");
                        if(!code.matches("[a-zA-Z0-9_-]{43}"))throw new IllegalArgumentException();
                        TextView text=new TextView(PostlainActivity.this);text.setTextIsSelectable(true);
                        text.setPadding(dp(24),dp(16),dp(24),dp(10));text.setText(code);text.setTextColor(Color.WHITE);
                        social=new AlertDialog.Builder(PostlainActivity.this).setTitle(l("Single-use code · 10 min","Mã dùng một lần · 10 phút"))
                            .setView(text).setPositiveButton(l("Share","Chia sẻ"),(d,w)->studio.share(code))
                            .setNegativeButton(odyssey.tr("Close"),null)
                            .setNeutralButton(l("Revoke","Thu hồi"),(d,w)->friendRequest("cancel","")).show();
                        return;
                    }
                    if(!"list".equals(action)){friends();return;}
                    org.json.JSONArray names=json.getJSONArray("contacts");
                    String[] rows=new String[3+names.length()];
                    rows[0]=l("Create invitation","Tạo mã kết bạn");rows[1]=l("Enter code","Nhập mã kết bạn");
                    rows[2]=l("Revoke active code","Thu hồi mã đang dùng");
                    for(int i=0;i<names.length();i++)rows[3+i]="@"+names.getString(i);
                    social=new AlertDialog.Builder(PostlainActivity.this).setTitle(l("Friends","Bạn bè")+"  ·  "+names.length())
                        .setItems(rows,(d,i)->{
                            if(i==0)friendRequest("invite","");
                            else if(i==1)acceptFriend();
                            else if(i==2)friendRequest("cancel","");
                            else friendActions(rows[i].substring(1));
                        }).setNegativeButton(odyssey.tr("Close"),null).show();
                }catch(Exception ex){error("offline");}
            }
            public void error(String reason){
                if(!ready())return;
                toastLocal("unavailable".equals(reason)?"Code unavailable or already connected":"Friends unavailable. Check your connection and POSTLAIN ID.",
                    "unavailable".equals(reason)?"Mã không còn hiệu lực hoặc đã kết bạn":"Chưa tải được bạn bè. Kiểm tra mạng và POSTLAIN ID.");
            }
        });
    }
    private void acceptFriend(){
        EditText input=new EditText(this);input.setSingleLine();input.setHint(l("Paste code","Dán mã kết bạn"));
        social=new AlertDialog.Builder(this).setTitle(l("Add friend","Thêm bạn")).setView(input)
            .setNegativeButton(odyssey.tr("Cancel"),null).setPositiveButton(odyssey.tr("Add"),(d,w)->{
                String code=input.getText().toString().trim();
                if(code.matches("[a-zA-Z0-9_-]{43}"))friendRequest("accept",code);
                else toastLocal("Invalid code","Mã không hợp lệ");
            }).show();
    }
    private void friendActions(String username){
        social=new AlertDialog.Builder(this).setTitle("@"+username).setItems(new String[]{
            l("Share a game invitation","Chia sẻ lời mời chơi"),l("Remove friend","Hủy kết bạn")},(d,i)->{
            if(i==1){
                social=new AlertDialog.Builder(this).setTitle(l("Remove friend","Hủy kết bạn")+" @"+username+"?")
                    .setNegativeButton(odyssey.tr("Cancel"),null).setPositiveButton(odyssey.tr("Remove"),(q,w)->friendRequest("remove",username)).show();
                return;
            }
            java.util.List<InstalledAppStore.Entry> games=InstalledAppStore.load(this);
            if(games.isEmpty()){showApps(true);return;}
            String[] titles=new String[games.size()];
            for(int j=0;j<games.size();j++)titles[j]=games.get(j).label;
            social=new AlertDialog.Builder(this).setTitle(l("Select a game","Chọn trò chơi")).setItems(titles,(q,j)->
                studio.share("@"+username+l(", join me in ",", chơi cùng mình nhé · ")+titles[j]+"\nhttps://play.google.com/store/apps/details?id="+Uri.encode(games.get(j).pkg))).show();
        }).show();
    }
    private int scanGeneration;
    private void discoverGames(){
        if(!identityUnlocked||destroyed||handle==0||!resumed)return;
        final int generation=++scanGeneration;
        final long session=handle;
        pickerIo.execute(()->{
            try{
                PackageManager pm=getPackageManager();
                Intent launcher=new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER);
                java.util.Map<String,InstalledAppStore.Entry> games=new java.util.LinkedHashMap<>();
                java.util.HashSet<String> visible=new java.util.HashSet<>();
                java.util.LinkedHashSet<String> defaults=new java.util.LinkedHashSet<>();
                for(ResolveInfo ri:pm.queryIntentActivities(launcher,0)){
                    if(ri.activityInfo==null||!ri.activityInfo.exported||!ri.activityInfo.enabled)continue;
                    String pkg=ri.activityInfo.packageName;
                    if(getPackageName().equals(pkg))continue;
                    visible.add(pkg);
                    android.content.pm.ApplicationInfo app=ri.activityInfo.applicationInfo;
                    if(app==null||app.category!=android.content.pm.ApplicationInfo.CATEGORY_GAME)continue;
                    String label=String.valueOf(ri.loadLabel(pm)).replace('\n',' ').trim();
                    if(label.isEmpty()||label.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>120)label=pkg;
                    games.put(pkg,new InstalledAppStore.Entry(pkg,label));
                }
                if(visible.isEmpty())return;
                Intent[] common={new Intent(Intent.ACTION_DIAL),new Intent(Intent.ACTION_SENDTO,Uri.parse("smsto:")),
                    new Intent(Intent.ACTION_VIEW,Uri.parse("https://postlain.com/")),
                    new Intent(android.provider.MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA),
                    Intent.makeMainSelectorActivity(Intent.ACTION_MAIN,Intent.CATEGORY_APP_EMAIL),
                    Intent.makeMainSelectorActivity(Intent.ACTION_MAIN,Intent.CATEGORY_APP_CALENDAR),
                    Intent.makeMainSelectorActivity(Intent.ACTION_MAIN,Intent.CATEGORY_APP_MAPS),
                    Intent.makeMainSelectorActivity(Intent.ACTION_MAIN,Intent.CATEGORY_APP_GALLERY)};
                for(Intent action:common){
                    ResolveInfo info=pm.resolveActivity(action,PackageManager.MATCH_DEFAULT_ONLY);
                    if(info!=null&&info.activityInfo!=null&&visible.contains(info.activityInfo.packageName))
                        defaults.add(info.activityInfo.packageName);
                }
                mainHandler.post(()->{
                    if(destroyed||generation!=scanGeneration||!identityUnlocked||handle!=session||!resumed)return;
                    SharedPreferences prefs=getPreferences(MODE_PRIVATE);
                    if(!prefs.getBoolean("home_locked",false)&&!prefs.contains(homeKey)&&!defaults.isEmpty()){
                        prefs.edit().putString(homeKey,android.text.TextUtils.join(",",defaults)).apply();
                        hideWorkspace();syncWorkspace();
                    }
                    java.util.List<InstalledAppStore.Entry> items=InstalledAppStore.load(this);
                    java.util.ArrayList<InstalledAppStore.Entry> removed=new java.util.ArrayList<>(),added=new java.util.ArrayList<>();
                    for(InstalledAppStore.Entry item:items){
                        games.remove(item.pkg);
                        if(!visible.contains(item.pkg))removed.add(item);
                    }
                    items.removeAll(removed);
                    for(InstalledAppStore.Entry item:games.values()){
                        if(items.size()>=256)break;
                        if(prefs.getBoolean("hidden_game."+item.pkg,false))continue;
                        items.add(item);added.add(item);
                    }
                    if(added.isEmpty()&&removed.isEmpty())return;
                    if(!InstalledAppStore.save(this,items))return;
                    for(InstalledAppStore.Entry item:removed){
                        nativeUnpin(handle,item.pkg);
                        if(item.pkg.equals(prefs.getString("last_app",null)))prefs.edit().remove("last_app").apply();
                    }
                    for(InstalledAppStore.Entry item:added)nativeInstalledAdd(handle,item.pkg,item.label);
                    refreshShelf();wakeFrames();
                });
            }catch(RuntimeException unavailable){Log.w(TAG,"Local game discovery unavailable");}
        });
    }
    private void recordGame(String pkg){
        if(overlayEnabled)drawRibbon(false);
        if(nativeAppOpened(handle,pkg)!=0)return;
        InstalledAppStore.opened(this,pkg);
        getPreferences(MODE_PRIVATE).edit().putString("last_app",pkg).putBoolean("recent_file",false).apply();
        refreshShelf();
    }
    private void gameOptions(String pkg){
        if(pkg==null)return;
        new AlertDialog.Builder(this).setTitle(odyssey.tr("Game options"))
            .setItems(new String[]{odyssey.tr("Play"),l("App info","Thông tin ứng dụng"),odyssey.tr("Manage games"),l("Invite a friend","Mời chơi cùng"),l("Friends","Bạn bè")},(dialog,which)->{
                if(!identityUnlocked||handle==0)return;
                if(which==4){friends();return;}
                if(which==3){
                    studio.share("Join me in "+appTitle(pkg)+" · https://play.google.com/store/apps/details?id="+Uri.encode(pkg));return;
                }
                if(which==2){showApps(true);return;}
                if(which==0&&launchInstalledPackage(pkg)){recordGame(pkg);return;}
                if(which==1)try{
                    startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,Uri.fromParts("package",pkg,null)));
                    return;
                }catch(RuntimeException ignored){}
                Toast.makeText(this,"App unavailable",Toast.LENGTH_SHORT).show();
            }).show();
    }
    // Move an entire folder together. A short hold without a drag opens its editor.
    private void draggable(TextView tile,java.util.List<String> members){
        if(getPreferences(MODE_PRIVATE).getBoolean("home_locked",false))return;
        tile.setOnLongClickListener(v->v.startDragAndDrop(android.content.ClipData.newPlainText("POSTLAIN",""),new View.DragShadowBuilder(v),members,0));
        tile.setOnDragListener((v,event)->{
            if(!(event.getLocalState() instanceof java.util.List))return false;
            switch(event.getAction()){
                case android.view.DragEvent.ACTION_DRAG_ENTERED:v.setAlpha(.5f);break;
                case android.view.DragEvent.ACTION_DRAG_EXITED:
                case android.view.DragEvent.ACTION_DRAG_ENDED:v.setAlpha(1);break;
                case android.view.DragEvent.ACTION_DROP:
                    v.setAlpha(1);
                    if(!identityUnlocked||getPreferences(MODE_PRIVATE).getBoolean("home_locked",false))return false;
                    java.util.ArrayList<String> order=favorites(),moving=new java.util.ArrayList<>();
                    for(Object obj:(java.util.List<?>)event.getLocalState())if(obj instanceof String&&order.contains(obj))moving.add((String)obj);
                    if(moving.isEmpty())return false;
                    if(members.equals(moving)){
                        editFavorite(moving.get(0),()->{hideWorkspace();syncWorkspace();});return true;
                    }
                    boolean after=order.indexOf(moving.get(0))<order.indexOf(members.get(0));
                    order.removeAll(moving);
                    int at=order.indexOf(members.get(0));
                    if(at<0)return false;
                    if(after)at=order.lastIndexOf(members.get(members.size()-1))+1;
                    order.addAll(at,moving);
                    getPreferences(MODE_PRIVATE).edit().putString(homeKey,android.text.TextUtils.join(",",order)).apply();
                    workspace.post(()->{hideWorkspace();syncWorkspace();});break;
                default:break;
            }
            return true;
        });
    }
    private void hideWorkspace(){
        if(workspace!=null){
            workspace.setVisibility(View.GONE);
            workspace.removeAllViews();
        }
        if(listening){
            listening=false;
            try{widgets.stopListening();}catch(RuntimeException ignored){}
        }
    }
    private void syncWorkspace(){
        if(workspace==null)return;
        boolean show=resumed&&identityUnlocked&&handle!=0&&attached&&!faulted&&surfaceH>surfaceW&&
            nativeCurrentRoute(handle)==1&&nativeMode(handle)==0;
        if(!show){
            if(workspace.getVisibility()==View.VISIBLE)hideWorkspace();
            return;
        }
        if(workspace.getVisibility()==View.VISIBLE)return;
        FrameLayout.LayoutParams layout=new FrameLayout.LayoutParams(-1,Math.round(surfaceH*.585f));
        layout.topMargin=Math.round(surfaceH*.096f);
        layout.leftMargin=layout.rightMargin=Math.round(surfaceW*.05f);
        workspace.setLayoutParams(layout);
        workspace.setVisibility(View.VISIBLE);
        View top=null;
        int id=getPreferences(MODE_PRIVATE).getInt("widget",-1);
        if(id>=0)try{
            android.appwidget.AppWidgetProviderInfo info=android.appwidget.AppWidgetManager.getInstance(this).getAppWidgetInfo(id);
            if(info!=null){
                widgetHost().startListening();
                listening=true;
                android.appwidget.AppWidgetHostView view=widgets.createView(this,id,info);
                float density=getResources().getDisplayMetrics().density;
                int w=(int)(surfaceW*.9f/density),h=(int)(surfaceH*.26f/density);
                view.updateAppWidgetSize(null,w,h,w,h);
                top=view;
            }
        }catch(RuntimeException ignored){}
        if(top==null){
            android.widget.LinearLayout time=new android.widget.LinearLayout(this);
            time.setOrientation(android.widget.LinearLayout.VERTICAL);
            time.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
            time.setPadding(dp(12),0,dp(8),0);
            for(String format:new String[]{"HH:mm","EEEE, d MMMM"}){
                android.widget.TextClock clock=new android.widget.TextClock(this);
                clock.setFormat12Hour(format.equals("HH:mm")?"h:mm a":format);
                clock.setFormat24Hour(format);
                clock.setTextColor(format.equals("HH:mm")?Color.WHITE:0xffc8d8f4);
                clock.setTextSize(format.equals("HH:mm")?56:14);
                clock.setTypeface(Typeface.create(format.equals("HH:mm")?"sans-serif":"sans-serif-medium",0));
                clock.setSingleLine(true);
                clock.setAutoSizeTextTypeUniformWithConfiguration(13,format.equals("HH:mm")?56:14,1,android.util.TypedValue.COMPLEX_UNIT_SP);
                clock.setShadowLayer(dp(6),0,dp(2),0x80000000);
                clock.setLayoutParams(new android.widget.LinearLayout.LayoutParams(-1,-2));
                time.addView(clock);
            }
            time.setOnLongClickListener(v->{editHome();return true;});
            top=time;
        }
        workspace.addView(top,new android.widget.LinearLayout.LayoutParams(-1,0,46));
        android.widget.ScrollView scroll=new android.widget.ScrollView(this);
        android.widget.GridLayout grid=new android.widget.GridLayout(this);
        grid.setColumnCount(4);
        scroll.setPadding(0,dp(5),0,0);
        scroll.setVerticalScrollBarEnabled(false);
        scroll.addView(grid);
        workspace.addView(scroll,new android.widget.LinearLayout.LayoutParams(-1,0,54));
        java.util.LinkedHashMap<String,java.util.List<String>> groups=new java.util.LinkedHashMap<>();
        for(String pkg:favorites()){
            String group=getPreferences(MODE_PRIVATE).getString("group."+pkg,"");
            groups.computeIfAbsent(group.isEmpty()?"."+pkg:group,k->new java.util.ArrayList<>()).add(pkg);
        }
        for(java.util.Map.Entry<String,java.util.List<String>> item:groups.entrySet()){
            java.util.List<String> members=item.getValue();
            String pkg=members.get(0);
            boolean folder=!item.getKey().startsWith(".");
            android.graphics.drawable.Drawable icon=null;
            try{if(!folder)icon=getPackageManager().getApplicationIcon(pkg);}catch(Exception ignored){}
            android.widget.TextView tile=homeTile(grid,folder?item.getKey():appTitle(pkg),icon,
                folder?android.R.drawable.ic_menu_agenda:android.R.drawable.sym_def_app_icon);
            tile.setOnClickListener(v->{
                if(!folder){openFavorite(pkg);return;}
                String[] labels=new String[members.size()];
                for(int i=0;i<labels.length;i++)labels[i]=appTitle(members.get(i));
                new AlertDialog.Builder(this).setTitle(item.getKey()).setItems(labels,
                    (d,index)->openFavorite(members.get(index))).show();
            });
            draggable(tile,members);
        }
        if(!getPreferences(MODE_PRIVATE).getBoolean("home_locked",false))homeTile(grid,odyssey.tr("Add apps"),null,android.R.drawable.ic_input_add).setOnClickListener(v->showApps(false,true));
    }
    private android.widget.TextView homeTile(android.widget.GridLayout grid,String label,android.graphics.drawable.Drawable icon,int fallback){
        android.widget.TextView tile=new android.widget.TextView(this);
        tile.setText(label);
        tile.setTextSize(12);
        tile.setShadowLayer(dp(3),0,1,Color.BLACK);
        tile.setTextColor(Color.WHITE);
        tile.setGravity(android.view.Gravity.CENTER);
        tile.setSingleLine(true);
        tile.setEllipsize(android.text.TextUtils.TruncateAt.END);
        if(icon==null)icon=getDrawable(fallback);
        if(icon!=null){
            icon=odyssey.mask(icon,Math.min(dp(49),Math.round(surfaceH*.083f)),fallback==android.R.drawable.ic_input_add);
            tile.setCompoundDrawables(null,icon,null,null);
            tile.setCompoundDrawablePadding(dp(7));
        }
        android.widget.GridLayout.LayoutParams p=new android.widget.GridLayout.LayoutParams();
        p.width=(surfaceW-2*Math.round(surfaceW*.05f))/4;
        p.height=Math.min(dp(96),Math.round(surfaceH*.147f));
        grid.addView(tile,p);
        return tile;
    }
    private String appTitle(String pkg){
        try{return getPackageManager().getApplicationLabel(getPackageManager().getApplicationInfo(pkg,0)).toString();}
        catch(Exception ignored){return pkg;}
    }
    private void openFavorite(String pkg){
        if(!identityUnlocked||handle==0)return;
        if(!launchInstalledPackage(pkg))Toast.makeText(this,"App unavailable",Toast.LENGTH_SHORT).show();
        else for(InstalledAppStore.Entry game:InstalledAppStore.load(this))if(game.pkg.equals(pkg)){recordGame(pkg);break;}
    }
    private java.util.ArrayList<String> favorites(){
        java.util.ArrayList<String> list=new java.util.ArrayList<>();
        String raw=getPreferences(MODE_PRIVATE).getString(homeKey,"");
        if(!raw.isEmpty())java.util.Collections.addAll(list,raw.split(","));
        return list;
    }
    private void editFavorite(String pkg,Runnable updated){
        java.util.ArrayList<String> list=favorites();
        SharedPreferences prefs=getPreferences(MODE_PRIVATE);
        EditText group=new EditText(this);
        group.setSingleLine(true);
        group.setHint(l("Folder name (optional)","Tên thư mục (tùy chọn)"));
        group.setText(prefs.getString("group."+pkg,""));
        AlertDialog.Builder b=new AlertDialog.Builder(this).setTitle(appTitle(pkg)).setView(group)
            .setNegativeButton(odyssey.tr("Cancel"),null).setPositiveButton(l("Pin first","Ghim lên đầu"),(d,w)->{
                String name=group.getText().toString().trim();
                list.remove(pkg);list.add(0,pkg);
                prefs.edit().putString(homeKey,android.text.TextUtils.join(",",list))
                    .putString("group."+pkg,name.startsWith(".")?"":name).apply();
                updated.run();
            });
        if(list.contains(pkg))b.setNeutralButton(odyssey.tr("Remove"),(d,w)->{
            list.remove(pkg);
            prefs.edit().putString(homeKey,android.text.TextUtils.join(",",list)).remove("group."+pkg).apply();
            updated.run();
        });
        b.show();
    }
    private void editHome(){
        SharedPreferences prefs=getPreferences(MODE_PRIVATE);
        boolean locked=prefs.getBoolean("home_locked",false);
        String[] choices={odyssey.tr("Apps and folders"),l("Choose widget","Chọn tiện ích"),l("Restore clock","Khôi phục đồng hồ"),
            odyssey.tr("Default launcher"),locked?l("Unlock layout","Mở khóa bố cục"):l("Lock layout","Khóa bố cục")};
        new AlertDialog.Builder(this).setTitle("Personal").setItems(choices,(d,i)->{
            if(i==4){
                prefs.edit().putBoolean("home_locked",!locked).apply();
                hideWorkspace();syncWorkspace();return;
            }
            if(locked&&i!=3){Toast.makeText(this,"Unlock layout first",Toast.LENGTH_SHORT).show();return;}
            if(i==0){showApps(false,true);return;}
            if(i==2){replaceWidget(-1);return;}
            try{
                if(i==3){startActivity(new Intent(Settings.ACTION_HOME_SETTINGS));return;}
                int id=widgetHost().allocateAppWidgetId();
                getPreferences(MODE_PRIVATE).edit().putInt("pending_widget",id).apply();
                startActivityForResult(new Intent(android.appwidget.AppWidgetManager.ACTION_APPWIDGET_PICK)
                    .putExtra(android.appwidget.AppWidgetManager.EXTRA_APPWIDGET_ID,id),71);
            }catch(RuntimeException ex){cancelWidget();Toast.makeText(this,"System picker unavailable",Toast.LENGTH_SHORT).show();}
        }).show();
    }
    private android.appwidget.AppWidgetHost widgetHost(){
        if(widgets==null)widgets=new android.appwidget.AppWidgetHost(this,147);
        return widgets;
    }
    private void deleteWidget(int id){
        if(id>=0)try{widgetHost().deleteAppWidgetId(id);}catch(RuntimeException ignored){}
    }
    private void cancelWidget(){
        SharedPreferences prefs=getPreferences(MODE_PRIVATE);
        deleteWidget(prefs.getInt("pending_widget",-1));
        prefs.edit().remove("pending_widget").apply();
    }
    private void replaceWidget(int id){
        SharedPreferences prefs=getPreferences(MODE_PRIVATE);
        int old=prefs.getInt("widget",-1);
        hideWorkspace();
        prefs.edit().putInt("widget",id).remove("pending_widget").apply();
        if(old!=id)deleteWidget(old);
        syncWorkspace();
    }
    private void widgetResult(int request,int result){
        int id=getPreferences(MODE_PRIVATE).getInt("pending_widget",-1);
        if(id<0)return;
        if(result==RESULT_OK)try{
            android.appwidget.AppWidgetProviderInfo info=android.appwidget.AppWidgetManager.getInstance(this).getAppWidgetInfo(id);
            if(info!=null){
                if(request==71&&info.configure!=null)
                    widgetHost().startAppWidgetConfigureActivityForResult(this,id,0,72,null);
                else replaceWidget(id);
                return;
            }
        }catch(RuntimeException ignored){}
        cancelWidget();
    }

    private void showApps(boolean manage){showApps(manage,false);}
    private void showApps(boolean manage,boolean organize){
        if(organize&&getPreferences(MODE_PRIVATE).getBoolean("home_locked",false)){editHome();return;}
        if(!identityUnlocked||handle==0||destroyed)return;
        final int request=++pickerGeneration;
        pickerIo.execute(()->{
            try{
                PackageManager pm=getPackageManager();
                Intent launcher=new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER);
                java.util.Map<String,InstalledAppStore.Entry> byPackage=new java.util.LinkedHashMap<>();
                java.util.HashSet<String> pinned=new java.util.HashSet<>();
                for(InstalledAppStore.Entry item:InstalledAppStore.load(this)){
                    pinned.add(item.pkg);
                    if(manage)byPackage.put(item.pkg,item);
                }
                for(ResolveInfo ri:pm.queryIntentActivities(launcher,0)){
                    if(ri.activityInfo==null||!ri.activityInfo.exported)continue;
                    String pkg=ri.activityInfo.packageName;
                    if(getPackageName().equals(pkg))continue;
                    CharSequence label=ri.loadLabel(pm);
                    String name=label==null?pkg:label.toString().replace('\n',' ').trim();
                    if(name.isEmpty()||name.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>120)name=pkg;
                    byPackage.put(pkg,new InstalledAppStore.Entry(pkg,name));
                }
                java.util.ArrayList<InstalledAppStore.Entry> all=new java.util.ArrayList<>(byPackage.values());
                java.text.Collator order=java.text.Collator.getInstance();
                all.sort((a,b)->{
                    int rank=Boolean.compare(pinned.contains(b.pkg),pinned.contains(a.pkg));
                    return rank!=0?rank:order.compare(a.label,b.label);
                });
                mainHandler.post(()->{
                    if(request!=pickerGeneration||destroyed||!identityUnlocked||handle==0||!resumed)return;
                    showAppList(all,pinned,manage,organize);
                });
            }catch(RuntimeException ex){
                mainHandler.post(()->{if(!destroyed)Toast.makeText(this,"Apps unavailable",Toast.LENGTH_SHORT).show();});
            }
        });
    }

    private void showAppList(java.util.List<InstalledAppStore.Entry> all,java.util.Set<String> pinned,boolean manage,boolean organize){
        if(organize){pinned.clear();pinned.addAll(favorites());}
        android.widget.LinearLayout panel=new android.widget.LinearLayout(this);
        panel.setOrientation(android.widget.LinearLayout.VERTICAL);
        int dp=(int)getResources().getDisplayMetrics().density;
        panel.setPadding(16*dp,4*dp,16*dp,0);
        EditText filter=new EditText(this);
        filter.setHint(odyssey.tr("Search apps"));
        filter.setTextSize(16);
        filter.setSingleLine(true);
        panel.addView(filter);
        android.widget.ListView list=new android.widget.ListView(this);
        panel.addView(list,new android.widget.LinearLayout.LayoutParams(-1,getResources().getDisplayMetrics().heightPixels/2));
        java.util.ArrayList<InstalledAppStore.Entry> rows=new java.util.ArrayList<>();
        android.widget.ArrayAdapter<InstalledAppStore.Entry> adapter=
            new android.widget.ArrayAdapter<InstalledAppStore.Entry>(this,android.R.layout.simple_list_item_1,rows){
                @Override public android.view.View getView(int pos,android.view.View view,android.view.ViewGroup parent){
                    android.widget.TextView label=(android.widget.TextView)super.getView(pos,view,parent);
                    InstalledAppStore.Entry item=getItem(pos);
                    label.setText((pinned.contains(item.pkg)?"★  ":"")+item.label);
                    label.setSingleLine(true);
                    label.setEllipsize(android.text.TextUtils.TruncateAt.END);
                    label.setCompoundDrawablePadding(12*dp);
                    try{
                        android.graphics.drawable.Drawable icon=getPackageManager().getApplicationIcon(item.pkg);
                        icon=odyssey.mask(icon,dp(36),false);
                        label.setCompoundDrawablesRelative(icon,null,null,null);
                    }catch(PackageManager.NameNotFoundException|RuntimeException ex){
                        label.setCompoundDrawablesRelative(null,null,null,null);
                    }
                    return label;
                }
            };
        rows.addAll(all);
        list.setDivider(null);
        list.setAdapter(adapter);
        filter.addTextChangedListener(new android.text.TextWatcher(){
            public void beforeTextChanged(CharSequence s,int a,int b,int c){}
            public void onTextChanged(CharSequence s,int a,int b,int c){}
            public void afterTextChanged(android.text.Editable s){
                String q=s.toString().trim().toLowerCase(java.util.Locale.ROOT);
                rows.clear();
                for(InstalledAppStore.Entry item:all)
                    if(item.label.toLowerCase(java.util.Locale.ROOT).contains(q)||item.pkg.contains(q))rows.add(item);
                adapter.notifyDataSetChanged();
            }
        });
        AlertDialog.Builder builder=new AlertDialog.Builder(this).setView(panel)
            .setTitle(odyssey.tr(organize?"Apps and folders":manage?"Library · Tap to pin or unpin":"Apps"))
            .setNegativeButton(odyssey.tr("Close"),null);
        if(!manage&&!organize)builder.setNeutralButton(odyssey.tr("Default launcher"),(d,w)->{
            try{startActivity(new Intent(Settings.ACTION_HOME_SETTINGS));}
            catch(RuntimeException ex){Toast.makeText(this,"Home settings unavailable",Toast.LENGTH_SHORT).show();}
        });
        AlertDialog dialog=builder.create();
        drawer=dialog;
        dialog.setOnDismissListener(d->{if(drawer==dialog)drawer=null;});
        list.setOnItemClickListener((parent,view,pos,id)->{
            if(handle==0||!identityUnlocked||destroyed||pos>=rows.size())return;
            InstalledAppStore.Entry item=rows.get(pos);
            String pkg=item.pkg;
            if(organize){
                editFavorite(pkg,()->{
                    pinned.clear();pinned.addAll(favorites());adapter.notifyDataSetChanged();
                    hideWorkspace();syncWorkspace();
                });
                return;
            }
            if(!manage){
                if(launchInstalledPackage(pkg)){
                    if(pinned.contains(pkg))recordGame(pkg);
                    dialog.dismiss();
                }else Toast.makeText(this,"App is unavailable",Toast.LENGTH_SHORT).show();
                return;
            }
            boolean remove=pinned.contains(pkg);
            boolean saved=remove?InstalledAppStore.remove(this,pkg):InstalledAppStore.add(this,pkg,item.label);
            if(!saved){Toast.makeText(this,"Could not save selection",Toast.LENGTH_SHORT).show();return;}
            int status=remove?nativeUnpin(handle,pkg):nativeInstalledAdd(handle,pkg,item.label);
            if(status!=0){
                if(remove)InstalledAppStore.add(this,pkg,item.label);else InstalledAppStore.remove(this,pkg);
                Toast.makeText(this,"Could not update Game Hub",Toast.LENGTH_SHORT).show();return;
            }
            getPreferences(MODE_PRIVATE).edit().putBoolean("hidden_game."+pkg,remove).apply();
            if(remove){
                pinned.remove(pkg);
                if(pkg.equals(getPreferences(MODE_PRIVATE).getString("last_app",null)))
                    getPreferences(MODE_PRIVATE).edit().remove("last_app").apply();
            }else pinned.add(pkg);
            adapter.notifyDataSetChanged();
            refreshShelf();
            wakeFrames();
        });
        dialog.show();
        list.requestFocus();
    }
    private boolean launchInstalledPackage(String pkg){
        if(pkg==null||pkg.isEmpty())return false;
        try{
            Intent launch=getPackageManager().getLaunchIntentForPackage(pkg);
            if(launch==null)return false;
            launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(launch);
            return true;
        }catch(RuntimeException ex){
            Log.w(TAG,"package launch failed: "+pkg,ex);
            return false;
        }
    }

    private String displayName(Uri uri){
        try(Cursor c=getContentResolver().query(uri,new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(c!=null&&c.moveToFirst()){
                String name=c.getString(0);
                if(name!=null&&!name.isEmpty())return name.length()>128?name.substring(0,128):name;
            }
        }catch(RuntimeException ignored){}
        return "Untitled";
    }

    private void gameFile(Uri uri,String mime,String title,String platform){
        if(!"content".equals(uri.getScheme()))return;
        new AlertDialog.Builder(this).setTitle(title)
            .setMessage(platform+"\n"+l("Choose an installed player that supports this file. Only this file will be shared.",
                "Chọn ứng dụng đã cài có hỗ trợ định dạng này. Chỉ tệp này được cấp quyền đọc."))
            .setNegativeButton(odyssey.tr("Cancel"),null)
            .setPositiveButton(l("Open with","Mở bằng"),(dialog,i)->{
                if(!identityUnlocked||handle==0)return;
                try{
                    Intent intent=new Intent(Intent.ACTION_VIEW).setDataAndType(uri,mime==null||mime.isEmpty()?"application/octet-stream":mime)
                        .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                    intent.setClipData(android.content.ClipData.newRawUri(title,uri));
                    startActivity(intent);
                    markOpened(uri);
                }catch(RuntimeException ex){toastLocal("No compatible player available","Không tìm thấy ứng dụng tương thích");}
            }).show();
    }
    private void openContent(Uri uri){
        try{
            String type=getContentResolver().getType(uri);
            if(type!=null&&(type.startsWith("audio/")||type.startsWith("video/"))){
                studio.play(uri,()->markOpened(uri));return;
            }
            String[] files=nativeFileIndex(handle);
            if(files!=null)for(int i=0;i+4<files.length;i+=5){
                if(files[i+1].equals(uri.toString())&&"game".equals(files[i+4])&&!files[i+2].isEmpty()){
                    gameFile(uri,type,files[i],files[i+2]);return;
                }
            }
            Intent open=new Intent(Intent.ACTION_VIEW).setDataAndType(uri,type)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            startActivity(open);
            markOpened(uri);
        }catch(RuntimeException ex){Toast.makeText(this,"No compatible app or access was revoked",Toast.LENGTH_SHORT).show();}
    }
    private void markOpened(Uri uri){
            if(handle==0||!identityUnlocked)return;
            if(nativeContentOpened(handle,uri.toString())==0){
                SharedPreferences.Editor prefs=getPreferences(MODE_PRIVATE).edit().putBoolean("recent_file",true);
                String updated=nativeTakeLibrary(handle);
                if(updated!=null)prefs.putString("library",updated);
                prefs.apply();
            }
    }

    @Override public void doFrame(long t){
        framePending=false;
        if(!resumed||!attached||handle==0||destroyed||!hasPresentedFrame)return;
        lastFrameTime=Math.max(t,lastFrameTime+1);
        int st=nativeFrame(handle,lastFrameTime);
        if(st!=0){fail("frame",st);return;}
        syncDisplay();
        if(identityUnlocked&&surfaceH>surfaceW)syncWorkspace();
        if(++healthyFrames==60){nativeRecovered(2);nativeRecovered(3);}
        // Startup owns a continuous timeline. A settled Product scene sleeps until invalidated.
        if(nativeTimelineActive(handle)||healthyFrames<60||lastFrameTime<animateUntil)scheduleFrame();
    }
    @Override public void surfaceCreated(SurfaceHolder h){ /* Await nonzero surfaceChanged. */ }
    @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int he){
        if(w<=0||he<=0)return;
        int viewW=surface.getWidth(),viewH=surface.getHeight();
        if(viewW>0&&viewH>0){w=viewW;he=viewH;}
        boolean changed=surfaceW!=w||surfaceH!=he;
        surfaceW=w;surfaceH=he;surfaceReady=true;
        if(changed)restartForDimensions(w,he);
        else startForSurfaceIfReady();
    }
    @Override public void surfaceDestroyed(SurfaceHolder h){
        resetDisplay();
        surfaceReady=false;
        hasPresentedFrame=false;
        stopFrames();
        if(handle!=0){
            int st=nativeSurfaceLost(handle);
            if(st!=0){fail("surface detach",st);return;}
        }
        attached=false;
        surfaceReady=false;
        hasPresentedFrame=false;
    }
    @Override protected void onResume(){
        super.onResume(); resumed=true;
        if(studio!=null)studio.foreground();
        if(waitingInstallPermission){
            waitingInstallPermission=false;
            if(getPackageManager().canRequestPackageInstalls())installProductUpdate();
            else Toast.makeText(this,"Update cancelled",Toast.LENGTH_SHORT).show();
        }
        if(pendingOverlayPermission){
            pendingOverlayPermission=false;
            if(identityUnlocked&&canGamingOverlay())showGamingOverlay();
        }else if(gameRibbon!=null&&!ribbonOpen)closeRibbon();
        if(hasAllFilesAccess()&&!LauncherdataStore.ensureLayout())Log.w(TAG,"launcherdata layout unavailable");
        if(handle!=0){nativeOverlayCapability(handle,canGamingOverlay());nativeNotificationCapability(handle,Build.VERSION.SDK_INT<33||canNotify());}
        if(attached&&handle!=0&&!faulted){
            int st=nativeForeground(handle);
            if(st!=0){fail("resume foreground",st);return;}
        }
        startForSurfaceIfReady();
        if(identityUnlocked){refreshIdentityLeaseOnResume();discoverGames();}
        wakeFrames();
    }
    @Override protected void onPause(){
        if(studio!=null)studio.background();
        stickKey=0;
        hideWorkspace();
        resumed=false; stopFrames();
        if(handle!=0){
            int st=nativeBackground(handle);
            if(st!=0)fail("background",st);
        }
        super.onPause();
    }
    @Override public void onBackPressed(){
        if(resumed&&attached&&!faulted&&handle!=0&&nativeNavigateBack(handle)){
            handleProductAction();
            return;
        }
        super.onBackPressed();
    }
    private int stickKey;
    private long nextStick;
    @Override public boolean dispatchGenericMotionEvent(MotionEvent e){
        if(!e.isFromSource(InputDevice.SOURCE_JOYSTICK)||e.getActionMasked()!=MotionEvent.ACTION_MOVE||
           !resumed||faulted||!attached||handle==0||!identityUnlocked)return super.dispatchGenericMotionEvent(e);
        float x=e.getAxisValue(MotionEvent.AXIS_X),y=e.getAxisValue(MotionEvent.AXIS_Y);
        float level=Math.max(Math.abs(x),Math.abs(y));
        if(level<.33f){stickKey=0;return true;}
        if(level<.62f)return true;
        int key=Math.abs(x)>Math.abs(y)?(x>0?KeyEvent.KEYCODE_DPAD_RIGHT:KeyEvent.KEYCODE_DPAD_LEFT):
            (y>0?KeyEvent.KEYCODE_DPAD_DOWN:KeyEvent.KEYCODE_DPAD_UP);
        long event=e.getEventTime();
        if(key==stickKey&&event<nextStick)return true;
        nextStick=event+(stickKey==key?145:360);stickKey=key;
        nativeInputSource(handle,1,null);
        int status=nativeKey(handle,key,KeyEvent.ACTION_DOWN,event*1000000L);
        if(status==0)status=nativeKey(handle,key,KeyEvent.ACTION_UP,event*1000000L+1);
        if(status==0)handleProductAction();
        return true;
    }
    @Override public boolean dispatchKeyEvent(KeyEvent e){
        if(!resumed||faulted||!attached||handle==0)return super.dispatchKeyEvent(e);
        stopChime();
        int key=e.getKeyCode();
        if(key==KeyEvent.KEYCODE_VOLUME_UP||key==KeyEvent.KEYCODE_VOLUME_DOWN||key==KeyEvent.KEYCODE_VOLUME_MUTE||key==KeyEvent.KEYCODE_POWER||key==KeyEvent.KEYCODE_HOME||key==KeyEvent.KEYCODE_BACK)return super.dispatchKeyEvent(e);
        int a=e.getAction();
        if(a!=KeyEvent.ACTION_DOWN&&a!=KeyEvent.ACTION_UP)return super.dispatchKeyEvent(e);
        int source=e.getSource();
        boolean gamepad=(source&InputDevice.SOURCE_GAMEPAD)==InputDevice.SOURCE_GAMEPAD||(source&InputDevice.SOURCE_DPAD)==InputDevice.SOURCE_DPAD;
        if(gamepad){
            InputDevice device=e.getDevice();
            int id=device==null?-1:device.getId();
            if(id!=lastGamepadId){lastGamepadId=id;nativeInputSource(handle,1,device==null?"":device.getName());}
            else nativeInputSource(handle,1,null);
        }else if((source&InputDevice.SOURCE_KEYBOARD)==InputDevice.SOURCE_KEYBOARD)nativeInputSource(handle,2,null);
        int st=nativeKey(handle,e.getKeyCode(),a,e.getEventTime()*1000000L);
        if(st!=0)fail("key",st); else handleProductAction();
        return true;
    }
    @Override protected void onDestroy(){
        closePanels();
        if(studio!=null)studio.close();
        stopOverlay();
        destroyed=true; updateIo.shutdownNow(); pickerIo.shutdownNow(); if(drawer!=null)drawer.dismiss(); stopFrames(); stopChime();
        if(attached&&handle!=0){ voidDetach(); }
        if(handle!=0){
            int st=nativeDestroy(handle);
            if(st!=0)Log.e(TAG,"destroy failed; native ownership retained "+st);
            else handle=0;
        }
        if(identityIo!=null)identityIo.shutdownNow();
        super.onDestroy();
    }
    private void voidDetach(){
        int st=nativeSurfaceLost(handle);
        if(st!=0)Log.w(TAG,"destroy detach "+st);
        else attached=false;
    }

    private byte[] identityPublicKey(){
        try{
            String encoded=BuildConfig.POSTLAIN_IDENTITY_PUBLIC_KEY;
            if(encoded==null||encoded.isEmpty())return null;
            return java.util.Base64.getDecoder().decode(encoded);
        }catch(IllegalArgumentException ex){return null;}
    }

    private boolean identityTrustConfigured(){
        byte[] key=identityPublicKey();
        return key!=null&&key.length>=40&&BuildConfig.POSTLAIN_IDENTITY_KEY_ID!=null&&
               !BuildConfig.POSTLAIN_IDENTITY_KEY_ID.isEmpty();
    }

    private void restoreIdentityLease(){
        if(identityClient==null||!identityClient.hasLocalIdentity())return;
        // POSTLAIN ID is the account identity itself. A locally persisted subject
        // may restore the identity gate; entitlement is evaluated separately by
        // the feature/distribution path that actually requires it.
        String[] profile=identityClient.localProfile();
        if(profile==null)return;
        startupProfileId=profile[0];
        startupProfileName=profile[1];
        unlockVerifiedIdentity("local-postlain-id");
    }

    private void refreshProfile(){
        if(!identityUnlocked||identityBusy||identityClient==null)return;
        identityBusy=true;
        identityClient.profile(new PostlainNativeIdentityClient.Result(){
            public void success(String username){
                identityBusy=false;
                if(destroyed||!identityUnlocked||handle==0)return;
                startupProfileName=username;
                nativeIdentityProfile(handle,username,startupProfileId);
                nativeRefreshLibrary(handle);
                wakeFrames();
                Toast.makeText(PostlainActivity.this,"Profile updated",Toast.LENGTH_SHORT).show();
            }
            public void error(String reason){
                identityBusy=false;
                if(!destroyed)Toast.makeText(PostlainActivity.this,"Profile unavailable",Toast.LENGTH_SHORT).show();
            }
        });
    }

    private void startIdentitySignIn(){
        if(identityBusy||identityUnlocked||identityClient==null)return;
        identityBusy=true;
        Log.i(TAG,"POSTLAIN_GOOGLE_REQUEST");
        Toast.makeText(this,"Đang kết nối Google…",Toast.LENGTH_SHORT).show();
        try{
            requestGoogleIdentity();
        }catch(RuntimeException | LinkageError unavailable){
            identityFailed("google_provider_unavailable");
        }
    }

    private void requestGoogleIdentity(){
        identityClient.signIn(new PostlainNativeIdentityClient.Result(){
            @Override public void success(String postlainId){
                if(destroyed||isFinishing()||!identityBusy)return;
                if(postlainId==null||postlainId.isEmpty()){identityFailed("invalid_postlain_id");return;}
                startupProfileId=postlainId;
                identityClient.profile(new PostlainNativeIdentityClient.Result(){
                    @Override public void success(String username){
                        if(destroyed||isFinishing()||!identityBusy)return;
                        if(username==null||username.isEmpty())promptUsername();
                        else {startupProfileName=username;finishGoogleIdentity();}
                    }
                    @Override public void error(String reason){identityFailed(reason);}
                });
            }
            @Override public void error(String reason){identityFailed(reason);}
        });
    }

    private void promptUsername(){
        if(destroyed){identityBusy=false;return;}
        EditText input=new EditText(this);
        input.setSingleLine(true);
        input.setHint("3-24 letters, numbers or _");
        AlertDialog dialog=new AlertDialog.Builder(this)
            .setTitle("Tên người dùng POSTLAIN")
            .setMessage("Tên này là duy nhất và không thể đổi sau khi xác nhận.")
            .setView(input).setCancelable(false)
            .setPositiveButton("Tiếp tục",null)
            .setNegativeButton("Hủy",(d,w)->{identityBusy=false;completePendingHostAction(HOST_ACTION_GOOGLE_SIGN_IN,false);})
            .show();
        android.widget.Button submit=dialog.getButton(AlertDialog.BUTTON_POSITIVE);
        android.widget.Button cancel=dialog.getButton(AlertDialog.BUTTON_NEGATIVE);
        submit.setOnClickListener(v->{
            String name=input.getText().toString().trim();
            if(!name.matches("[A-Za-z0-9_]{3,24}")){input.setError("Dùng 3–24 chữ cái không dấu, số hoặc dấu _");return;}
            submit.setEnabled(false);cancel.setEnabled(false);input.setEnabled(false);
            identityClient.enrollUsername(name,new PostlainNativeIdentityClient.Result(){
                public void success(String accepted){
                    if(destroyed||!dialog.isShowing())return;
                    dialog.dismiss();startupProfileName=accepted;finishGoogleIdentity();
                }
                public void error(String reason){
                    if(destroyed||!dialog.isShowing())return;
                    submit.setEnabled(true);cancel.setEnabled(true);input.setEnabled(true);
                    input.setError("Không thể lưu. Kiểm tra kết nối hoặc thử tên khác.");
                }
            });
        });
    }

    private void finishGoogleIdentity(){
        identityClient.startupAvatar(bitmap->{
            try{
                if(destroyed||!identityBusy)return;
                if(bitmap!=null&&handle!=0){
                    int w=bitmap.getWidth(),h=bitmap.getHeight();int[] pixels=new int[w*h];
                    bitmap.getPixels(pixels,0,w,0,0,w,h);
                    int st=nativeIdentityAvatar(handle,pixels,w,h);
                    if(st!=0)Log.w(TAG,"optional startup avatar unavailable");
                }
                unlockVerifiedIdentity("google");
            }finally{if(bitmap!=null)bitmap.recycle();}
        });
    }

    private void unlockVerifiedIdentity(String source){
        studio.account(startupProfileId);
        if(handle!=0)nativePalette(handle,studio.palette());
        identityBusy=false;
        identityUnlocked=true;
        
        if(handle!=0){
            int st=nativeIdentityProfile(handle,startupProfileName,startupProfileId);
            if(st==0)st=nativeIdentityVerified(handle);
            if(st!=0){identityUnlocked=false;fail("identity gate",st);return;}
        }
        discoverGames();
        completePendingHostAction(HOST_ACTION_GOOGLE_SIGN_IN,true);
        wakeFrames();
        Log.i(TAG,"POSTLAIN ID unlocked by "+source);
    }

    private void refreshIdentityLeaseOnResume(){
        if(!identityUnlocked||identityBusy||identityClient==null||!identityTrustConfigured())return;
        identityClient.refreshLease(identityPublicKey(),BuildConfig.POSTLAIN_IDENTITY_KEY_ID,
          new PostlainNativeIdentityClient.Result(){
            @Override public void success(String tier){Log.i(TAG,"POSTLAIN signed lease refreshed");}
            @Override public void error(String reason){Log.i(TAG,"POSTLAIN lease refresh deferred");}
          });
    }

    private void refreshIdentityLease(){
        if(identityBusy||!identityUnlocked||identityClient==null)return;
        identityBusy=true;
        if(!identityTrustConfigured()){identityFailed("identity_trust_unconfigured");return;}
        identityClient.refreshLease(identityPublicKey(),BuildConfig.POSTLAIN_IDENTITY_KEY_ID,
          new PostlainNativeIdentityClient.Result(){
            @Override public void success(String tier){
                identityBusy=false;
                Toast.makeText(PostlainActivity.this,"POSTLAIN ID lease refreshed",Toast.LENGTH_SHORT).show();
            }
            @Override public void error(String reason){
                identityBusy=false;
                Toast.makeText(PostlainActivity.this,"POSTLAIN ID lease refresh failed",Toast.LENGTH_SHORT).show();
            }
          });
    }

    private void beginIdentityTransfer(){
        if(identityBusy||!identityUnlocked)return;
        qrScanner.scan("Scan new device QR",new PostlainQrScanner.Result(){
            @Override public void value(String raw){
                String hash=parseDeviceQr(raw);
                if(hash==null){Toast.makeText(PostlainActivity.this,"Invalid device QR",Toast.LENGTH_LONG).show();return;}
                createTransferFor(hash);
            }
            @Override public void error(String reason){if(!"cancelled".equals(reason))showTargetFallback();}
        });
    }
    private String parseDeviceQr(String raw){
        if(raw==null)return null;
        String prefix="POSTLAIN-ID-DEVICE:1:android:";
        if(!raw.startsWith(prefix))return null;
        String hash=raw.substring(prefix.length()).toLowerCase(java.util.Locale.ROOT);
        return hash.matches("[a-f0-9]{64}")?hash:null;
    }
    private void createTransferFor(String hash){
        identityBusy=true;
        identityClient.beginDeviceTransfer(hash,new PostlainNativeIdentityClient.Result(){
            @Override public void success(String token){
                identityBusy=false;
                showQrPayload("Transfer POSTLAIN ID","POSTLAIN-ID-TRANSFER:1:android:"+hash+":"+token,
                    "Scan this QR on the new device. It expires in 10 minutes.");
            }
            @Override public void error(String reason){identityFailed(reason);}
        });
    }
    private void showTargetFallback(){
        EditText target=new EditText(this);target.setSingleLine(true);target.setHint("64-character target device code");
        new AlertDialog.Builder(this).setTitle(odyssey.tr("Enter new device code")).setView(target)
          .setPositiveButton("Create transfer",(d,w)->{
            String hash=target.getText().toString().trim().toLowerCase(java.util.Locale.ROOT);
            if(hash.matches("[a-f0-9]{64}"))createTransferFor(hash);
            else Toast.makeText(this,"Invalid target device code",Toast.LENGTH_LONG).show();
          }).setNegativeButton(odyssey.tr("Cancel"),null).show();
    }

    private void receiveIdentityTransfer(){
        if(identityBusy)return;
        identityIo.execute(()->{
            try{
                String code=identityClient.deviceHash();
                runOnUiThread(()->showReceiveTransferDialog(code));
            }catch(Exception ex){runOnUiThread(()->identityFailed("device_identity_failed"));}
        });
    }
    private void showReceiveTransferDialog(String deviceCode){
        String devicePayload="POSTLAIN-ID-DEVICE:1:android:"+deviceCode;
        showQrPayload("Receive POSTLAIN ID",devicePayload,
          "Scan this QR with the old device. Then tap Scan transfer QR.",
          ()->qrScanner.scan("Scan transfer QR",new PostlainQrScanner.Result(){
            @Override public void value(String raw){completeIdentityTransfer(raw,deviceCode);}
            @Override public void error(String reason){if(!"cancelled".equals(reason))showTransferFallback(deviceCode);}
          }));
    }
    private void showTransferFallback(String deviceCode){
        EditText payload=new EditText(this);payload.setSingleLine(false);payload.setHint("Paste transfer payload");
        new AlertDialog.Builder(this).setTitle(odyssey.tr("Paste transfer payload")).setView(payload)
          .setPositiveButton("Transfer",(d,w)->completeIdentityTransfer(payload.getText().toString().trim(),deviceCode))
          .setNegativeButton(odyssey.tr("Cancel"),null).show();
    }
    private void completeIdentityTransfer(String payload,String expectedDevice){
        String[] parts=payload.split(":",5);
        if(parts.length!=5||!"POSTLAIN-ID-TRANSFER".equals(parts[0])||!"1".equals(parts[1])||
           !"android".equals(parts[2])||!expectedDevice.equals(parts[3])||
           !parts[4].matches("[A-Za-z0-9_-]{32,128}")){
            Toast.makeText(this,"Invalid or wrong-device transfer QR",Toast.LENGTH_LONG).show();return;
        }
        identityBusy=true;
        identityClient.completeDeviceTransfer(parts[4],new PostlainNativeIdentityClient.Result(){
            @Override public void success(String ignored){
                identityBusy=false;lockIdentity("device_transfer_completed");
                Toast.makeText(PostlainActivity.this,"Device moved. Sign in with Google once to finish.",Toast.LENGTH_LONG).show();
            }
            @Override public void error(String reason){identityFailed(reason);}
        });
    }
    private void showQrPayload(String title,String payload,String message){showQrPayload(title,payload,message,null);}
    private void showQrPayload(String title,String payload,String message,Runnable action){
        try{
            BitMatrix bits=new QRCodeWriter().encode(payload,BarcodeFormat.QR_CODE,720,720);
            Bitmap bitmap=Bitmap.createBitmap(720,720,Bitmap.Config.ARGB_8888);
            for(int y=0;y<720;y++)for(int x=0;x<720;x++)bitmap.setPixel(x,y,bits.get(x,y)?Color.BLACK:Color.WHITE);
            ImageView image=new ImageView(this);image.setImageBitmap(bitmap);image.setAdjustViewBounds(true);
            EditText text=new EditText(this);text.setText(payload);text.setSelectAllOnFocus(true);
            LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);box.addView(image);box.addView(text);
            AlertDialog.Builder b=new AlertDialog.Builder(this).setTitle(title).setMessage(message).setView(box)
              .setNeutralButton("Copy",(d,w)->copyTransfer(payload)).setNegativeButton(odyssey.tr("Close"),null);
            if(action!=null)b.setPositiveButton("Scan transfer QR",(d,w)->action.run());
            b.show();
        }catch(Exception ex){showCopyableTransferPayload(payload);}
    }
    private void copyTransfer(String payload){
        android.content.ClipboardManager cm=(android.content.ClipboardManager)getSystemService(CLIPBOARD_SERVICE);
        if(cm!=null)cm.setPrimaryClip(android.content.ClipData.newPlainText("POSTLAIN ID",payload));
    }
    private void showCopyableTransferPayload(String payload){
        EditText value=new EditText(this);value.setText(payload);value.setSelectAllOnFocus(true);value.setSingleLine(false);
        new AlertDialog.Builder(this).setTitle("POSTLAIN ID payload").setView(value)
          .setPositiveButton("Copy",(d,w)->copyTransfer(payload)).setNegativeButton(odyssey.tr("Close"),null).show();
    }

    private void signOutIdentity(){
        if(identityBusy)return;
        new AlertDialog.Builder(this).setTitle(odyssey.tr("Sign out of POSTLAIN ID?"))
            .setMessage("Local session and offline entitlement will be removed from this device.")
            .setPositiveButton(odyssey.tr("Sign out"),(d,w)->{
                identityBusy=true;
                identityClient.signOut(new PostlainNativeIdentityClient.Result(){
                    @Override public void success(String result){
                        identityBusy=false;lockIdentity("signed_out");
                        Toast.makeText(PostlainActivity.this,"Signed out",Toast.LENGTH_SHORT).show();
                    }
                    @Override public void error(String reason){
                        identityBusy=false;identityClient.clearLocalIdentity();lockIdentity("local_logout");
                    }
                });
            }).setNegativeButton(odyssey.tr("Cancel"),null).show();
    }

    private void lockIdentity(String reason){
        closePanels();
        resetDisplay();
        studio.close();
        stopOverlay();
        ++folderGeneration; ++pickerGeneration; if(drawer!=null)drawer.dismiss();
        hideWorkspace();
        resizeRoute=0;identityBusy=false;identityUnlocked=false;startupProfileName="";startupProfileId="";
        if(handle!=0){
            int st=nativeIdentityLocked(handle);
            if(st!=0){fail("identity lock",st);return;}
        }
        wakeFrames();
        Log.i(TAG,"POSTLAIN ID locked: "+reason);
    }

    private void identityFailed(String reason){
        if(destroyed)return;
        identityBusy=false;
        completePendingHostAction(HOST_ACTION_GOOGLE_SIGN_IN,false);
        if(destroyed||isFinishing())return;
        Log.w(TAG,"POSTLAIN ID remains locked: "+reason);
        wakeFrames();
        String message;
        switch(reason){
            case "sign_in_failed_8":
                new AlertDialog.Builder(this).setTitle("Chuyển POSTLAIN ID")
                    .setMessage("Tài khoản đang liên kết với thiết bị khác. Dùng thiết bị cũ để xác nhận chuyển sang máy này.")
                    .setPositiveButton("Nhận tài khoản",(d,w)->receiveIdentityTransfer())
                    .setNegativeButton("Hủy",null).show();
                return;
            case "native_backend_unavailable":message="Không kết nối được POSTLAIN. Kiểm tra mạng rồi thử lại.";break;
            case "sign_in_failed_5":message="Đã hủy đăng nhập Google.";break;
            case "sign_in_failed_6":case "google_provider_unavailable":
                message="Không mở được trình đăng nhập Google. Kiểm tra Dịch vụ Google Play.";break;
            case "sign_in_failed_7":message="Không tìm thấy tài khoản Google trên máy.";break;
            default:message="Đăng nhập POSTLAIN chưa thành công. Vui lòng thử lại.";
        }
        Toast.makeText(this,message,Toast.LENGTH_LONG).show();
    }

    private static int[] vietnameseCodepoints(){
        // Vietnamese precomposed letters plus combining marks commonly emitted by input methods.
        String chars="ÀÁẠẢÃÂẦẤẬẨẪĂẰẮẶẲẴÈÉẸẺẼÊỀẾỆỂỄÌÍỊỈĨÒÓỌỎÕÔỒỐỘỔỖƠỜỚỢỞỠÙÚỤỦŨƯỪỨỰỬỮỲÝỴỶỸĐàáạảãâầấậẩẫăằắặẳẵèéẹẻẽêềếệểễìíịỉĩòóọỏõôồốộổỗơờớợởỡùúụủũưừứựửữỳýỵỷỹđ";
        return chars.codePoints().distinct().toArray();
    }
    private static byte[] createUnicodeFont(int[] codepoints){
        final int cw=48,ch=80,cols=8,rows=(codepoints.length+cols-1)/cols;
        Bitmap b=Bitmap.createBitmap(cw*cols,ch*rows,Bitmap.Config.ARGB_8888);
        try{
            Canvas canvas=new Canvas(b);Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG|Paint.LINEAR_TEXT_FLAG);
            p.setTypeface(Typeface.create("sans-serif",Typeface.NORMAL));p.setTextSize(44f);p.setColor(Color.WHITE);
            for(int n=0;n<codepoints.length;++n)canvas.drawText(new String(Character.toChars(codepoints[n])),(n%cols)*cw+2f,(n/cols)*ch+56f,p);
            int[] px=new int[b.getWidth()*b.getHeight()];byte[] alpha=new byte[px.length];
            b.getPixels(px,0,b.getWidth(),0,0,b.getWidth(),b.getHeight());
            for(int n=0;n<px.length;++n)alpha[n]=(byte)(px[n]>>>24);return alpha;
        }finally{b.recycle();}
    }

    private static byte[] createFont(){
        final int cw=48,ch=80,cols=16,rows=6;
        Bitmap b=Bitmap.createBitmap(cw*cols,ch*rows,Bitmap.Config.ARGB_8888);
        try{
            Canvas c=new Canvas(b); Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG|Paint.LINEAR_TEXT_FLAG);
            p.setTypeface(Typeface.create("sans-serif",Typeface.NORMAL));p.setTextSize(44f);p.setColor(Color.WHITE);
            for(int code=32;code<128;++code){int i=code-32;c.drawText(String.valueOf((char)code),(i%cols)*cw+2f,(i/cols)*ch+56f,p);}
            int[] px=new int[b.getWidth()*b.getHeight()];byte[] a=new byte[px.length];
            b.getPixels(px,0,b.getWidth(),0,0,b.getWidth(),b.getHeight());
            for(int i=0;i<px.length;++i)a[i]=(byte)(px[i]>>>24);
            return a;
        }finally{b.recycle();}
    }
}
