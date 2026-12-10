package com.postlain.launcher;

import android.widget.*;
import com.postlain.framework.ecosystem.PostlainNativeIdentityClient;
import android.os.*;
import android.content.Intent;
import android.provider.Settings;
import android.net.Uri;
import android.widget.TextView;
import java.util.concurrent.*;

public final class PostlainActivity extends androidx.activity.ComponentActivity {
    private PostlainNativeIdentityClient identityClient;
    private boolean identityBusy;
    private Runnable verified;
    void authenticate(Runnable next){
        if(identityBusy||identityClient==null)return;
        verified=next;
        // POSTLAIN ID is the server-side account id. The backend creates it
        // automatically on the first verified Google sign-in and returns the
        // same id for every later sign-in of that Google subject.
        if(identityClient.hasLocalIdentity()){
            unlockVerifiedIdentity();
            return;
        }
        identityBusy=true;
        identityClient.signIn(new PostlainNativeIdentityClient.Result(){
            @Override public void success(String postlainId){
                if(postlainId==null||postlainId.isEmpty()){
                    identityFailed("POSTLAIN ID không hợp lệ");
                    return;
                }
                unlockVerifiedIdentity();
            }
            @Override public void error(String reason){identityFailed(reason);}
        });
    }
    private void identityFailed(String reason){
        runOnUiThread(()->{
            identityBusy=false;
            Toast.makeText(this,reason,Toast.LENGTH_LONG).show();
        });
    }
    private void unlockVerifiedIdentity(){
        identityBusy=false;
        if(!isDestroyed()&&!isFinishing()&&verified!=null){
            Runnable next=verified;
            verified=null;
            next.run();
        }
    }

    static { System.loadLibrary("postlain_product_android"); }
    private static final ExecutorService identityIo=Executors.newSingleThreadExecutor();
    private long handle;
    private native long nativeCore(int width,int height);
    private native int nativeDistributionBegin(long h,String id,String objectKey,String targetDirectory,long version,long size,long digest,long minimumAbi,int kind,long capabilities,String sha256,long platformAbi);
    private native int nativeDistributionCommit(long h,String sha256,boolean activationOk);
    private native int nativeDistributionAbort(long h);
    private native long nativePlatformAbi(long h);
    private ModuleAutoUpdateManager updates;
    private TextView status;
    @Override protected void onCreate(Bundle state){
        super.onCreate(state);
        android.util.DisplayMetrics display=getResources().getDisplayMetrics();
        handle=nativeCore(display.widthPixels,display.heightPixels);
        status=new TextView(this);
        status.setGravity(android.view.Gravity.CENTER);
        setContentView(status);
        Executor main=new Handler(Looper.getMainLooper())::post;
        identityClient=new PostlainNativeIdentityClient(this,identityIo,main);
        DistributionCoordinator distribution=new DistributionCoordinator(this,identityIo,main,new DistributionCoordinator.NativeTransaction(){
            @Override public int begin(String id,String objectKey,String targetDirectory,long version,long size,long digest,long minimumAbi,int kind,long capabilities,String sha256,long platformAbi){
                return handle==0?1:nativeDistributionBegin(handle,id,objectKey,targetDirectory,version,size,digest,minimumAbi,kind,capabilities,sha256,platformAbi);
            }
            @Override public int commit(String sha256,boolean activationOk){
                return handle==0?1:nativeDistributionCommit(handle,sha256,activationOk);
            }
            @Override public void abort(){if(handle!=0)nativeDistributionAbort(handle);}
        });
        updates=new ModuleAutoUpdateManager(this,identityIo,distribution);
        updates.onComplete=this::loadScene;
        ProductUpdateManager product=new ProductUpdateManager(this,identityIo,main,distribution);
        if(handle!=0)product.checkAndInstall(false,(available,reason)->{
            if(!available||isDestroyed()||isFinishing())return;
            new android.app.AlertDialog.Builder(this).setTitle("Cập nhật POSTLAIN")
                .setMessage(reason).setNegativeButton("Để sau",null)
                .setPositiveButton("Cài đặt",(dialog,which)->{
                    if(!getPackageManager().canRequestPackageInstalls()){
                        startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+getPackageName())));
                        android.widget.Toast.makeText(this,"Cấp quyền rồi mở lại ứng dụng",1).show();
                        return;
                    }
                    product.checkAndInstall(true,(ok,message)->android.widget.Toast.makeText(this,message,1).show());
                }).show();
        });
        status.setOnClickListener(v->{
            if(Build.VERSION.SDK_INT>=30&&!Environment.isExternalStorageManager()){
                try{startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,Uri.parse("package:"+getPackageName())));}
                catch(android.content.ActivityNotFoundException e){startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));}
            }else if(Build.VERSION.SDK_INT<30&&checkSelfPermission(android.Manifest.permission.WRITE_EXTERNAL_STORAGE)!=0){
                requestPermissions(new String[]{android.Manifest.permission.WRITE_EXTERNAL_STORAGE},1);
            }else refresh();
        });
    }
    @Override protected void onResume(){super.onResume();refresh();}
    private boolean loaded;
    private void refresh(){
        if(handle==0){status.setText("Không khởi tạo được lõi POSTLAIN");return;}
        if(Build.VERSION.SDK_INT>=30?!Environment.isExternalStorageManager():checkSelfPermission(android.Manifest.permission.WRITE_EXTERNAL_STORAGE)!=0){
            status.setText("Chạm để cấp quyền lưu module");return;
        }
        if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty()){
            status.setText("Thiếu cấu hình cập nhật module");return;
        }
        status.setText("POSTLAIN · Lõi đang chạy\nChạm để kiểm tra cập nhật module");
        updates.check(nativePlatformAbi(handle));
        loadScene();
    }
    private void loadScene(){
        if(!loaded&&!isDestroyed()){
            identityIo.execute(()->{
                byte[] data=LauncherdataStore.asset(this,"postlain.startup",65536);
                String document=data==null?null:new String(data,java.nio.charset.StandardCharsets.UTF_8);
                runOnUiThread(()->{
                    if(!loaded&&!isFinishing()&&!isDestroyed()&&document!=null){
                        loaded=true;
                        ModuleScreen.open(this,document,status);
                    }
                });
            });
        }
    }
}
