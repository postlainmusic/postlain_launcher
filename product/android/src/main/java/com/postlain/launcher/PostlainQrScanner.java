package com.postlain.launcher;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.pm.PackageManager;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import androidx.camera.core.CameraSelector;
import androidx.camera.core.ImageAnalysis;
import androidx.camera.core.ImageProxy;
import androidx.camera.core.Preview;
import androidx.camera.lifecycle.ProcessCameraProvider;
import androidx.camera.view.PreviewView;
import androidx.core.content.ContextCompat;
import androidx.lifecycle.LifecycleOwner;
import com.google.common.util.concurrent.ListenableFuture;
import com.google.mlkit.vision.barcode.BarcodeScanner;
import com.google.mlkit.vision.barcode.BarcodeScanning;
import com.google.mlkit.vision.barcode.common.Barcode;
import com.google.mlkit.vision.common.InputImage;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

final class PostlainQrScanner {
  interface Result { void value(String raw); void error(String reason); }
  private final Activity activity;
  PostlainQrScanner(Activity activity){this.activity=activity;}

  void scan(String title,Result result){
    if(activity.checkSelfPermission(Manifest.permission.CAMERA)!=PackageManager.PERMISSION_GRANTED){
      result.error("camera_permission_missing");return;
    }
    PreviewView preview=new PreviewView(activity);
    FrameLayout box=new FrameLayout(activity);
    box.addView(preview,new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,720));
    AlertDialog dialog=new AlertDialog.Builder(activity).setTitle(title).setView(box)
      .setNegativeButton("Cancel",(d,w)->result.error("cancelled")).create();
    ExecutorService analyzer=Executors.newSingleThreadExecutor();
    BarcodeScanner scanner=BarcodeScanning.getClient();
    AtomicBoolean delivered=new AtomicBoolean();
    final ProcessCameraProvider[] provider={null};
    dialog.setOnDismissListener(d->{
      if(provider[0]!=null)provider[0].unbindAll();
      scanner.close();analyzer.shutdownNow();
    });
    dialog.show();
    ListenableFuture<ProcessCameraProvider> future=ProcessCameraProvider.getInstance(activity);
    future.addListener(()->{
      try{
        if(!dialog.isShowing())return;
        provider[0]=future.get();
        Preview p=new Preview.Builder().build();p.setSurfaceProvider(preview.getSurfaceProvider());
        ImageAnalysis analysis=new ImageAnalysis.Builder()
          .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST).build();
        analysis.setAnalyzer(analyzer,image->analyze(image,scanner,delivered,dialog,result));
        provider[0].unbindAll();
        provider[0].bindToLifecycle((LifecycleOwner)activity,CameraSelector.DEFAULT_BACK_CAMERA,p,analysis);
      }catch(Exception ex){
        activity.runOnUiThread(()->{if(dialog.isShowing())dialog.dismiss();result.error("camera_unavailable");});
      }
    },ContextCompat.getMainExecutor(activity));
  }

  private void analyze(ImageProxy proxy,BarcodeScanner scanner,AtomicBoolean delivered,
                       AlertDialog dialog,Result result){
    android.media.Image media=proxy.getImage();
    if(media==null){proxy.close();return;}
    InputImage image=InputImage.fromMediaImage(media,proxy.getImageInfo().getRotationDegrees());
    scanner.process(image).addOnSuccessListener(codes->{
      if(delivered.get())return;
      for(Barcode code:codes){
        String raw=code.getRawValue();
        if(raw!=null&&!raw.isEmpty()&&delivered.compareAndSet(false,true)){
          activity.runOnUiThread(()->{if(dialog.isShowing())dialog.dismiss();result.value(raw);});
          break;
        }
      }
    }).addOnCompleteListener(t->proxy.close());
  }
}
