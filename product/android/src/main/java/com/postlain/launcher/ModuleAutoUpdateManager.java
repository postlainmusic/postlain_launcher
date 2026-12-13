package com.postlain.launcher;

import android.app.Activity;
import android.content.SharedPreferences;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.concurrent.Executor;

/** Background updater for every downloadable POSTLAIN data/executable artifact. */
final class ModuleAutoUpdateManager {
    private static final String TAG="POSTLAIN-ModuleUpdate";
    private static final String PREFS="postlain_module_versions";
    private final Activity activity;
    private final Executor worker;
    private final DistributionCoordinator distribution;
    private static final java.util.concurrent.atomic.AtomicBoolean running=new java.util.concurrent.atomic.AtomicBoolean();

    private static final class Candidate {
        final String id;
        final long version;
        Candidate(String i,long v){id=i;version=v;}
    }

    ModuleAutoUpdateManager(Activity a,Executor w,DistributionCoordinator d){
        activity=a;worker=w;distribution=d;
    }

    /** First-install path: Foundation has no native Product session yet. */
    void installBootstrapStartup(DistributionCoordinator.Result result){
        if(result==null)return;
        if(!running.compareAndSet(false,true)){result.complete(false,"module updater busy");return;}
        worker.execute(()->{
            try{
                if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty())
                    throw new SecurityException("distribution trust not provisioned");
                JSONArray catalog=new JSONArray(new String(
                    DistributionCatalogClient.fetch(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,262144),
                    StandardCharsets.UTF_8));
                long legacy=-1,current=-1;
                for(int i=0;i<catalog.length();i++){
                    JSONObject e=catalog.getJSONObject(i);
                    String id=e.optString("id","");
                    if(StartupDelivery.LEGACY.equals(id)){if(legacy>0)throw new SecurityException("duplicate startup artifact");legacy=e.optLong("version",-1);}
                    if(StartupDelivery.CURRENT.equals(id)){if(current>0)throw new SecurityException("duplicate startup artifact");current=e.optLong("version",-1);}
                }
                if(current<=0&&legacy<=0)throw new SecurityException("startup artifact unavailable");
                final long legacyVersion=legacy,currentVersion=current;
                activity.runOnUiThread(()->{
                    DistributionCoordinator.Result done=(ok,reason)->{running.set(false);result.complete(ok,reason);};
                    if(currentVersion>0)distribution.installBootstrapStartup(StartupDelivery.CURRENT,currentVersion,(ok,reason)->{
                        if(!ok&&legacyVersion>0&&LauncherdataStore.activeModuleText(activity,StartupDelivery.LEGACY,64*1024)==null)distribution.installBootstrapStartup(StartupDelivery.LEGACY,legacyVersion,done);
                        else done.complete(ok,reason);
                    });
                    else if(LauncherdataStore.activeModuleText(activity,StartupDelivery.LEGACY,64*1024)!=null)done.complete(true,"legacy retained");
                    else distribution.installBootstrapStartup(StartupDelivery.LEGACY,legacyVersion,done);
                });
            }catch(Exception ex){
                running.set(false);
                activity.runOnUiThread(()->result.complete(false,safe(ex)));
            }
        });
    }

    synchronized void check(long platformAbi){
        if(platformAbi<=0||distribution==null)return;
        if(!running.compareAndSet(false,true))return;
        worker.execute(()->discover(platformAbi));
    }

    private void discover(long platformAbi){
        try{
            if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty())
                throw new SecurityException("distribution trust not provisioned");
            JSONArray catalog=new JSONArray(new String(
                DistributionCatalogClient.fetch(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,262144),
                StandardCharsets.UTF_8));
            ArrayList<Candidate> queue=new ArrayList<>();
            HashSet<String> ids=new HashSet<>();
            SharedPreferences versions=activity.getSharedPreferences(PREFS,Activity.MODE_PRIVATE);
            for(int i=0;i<catalog.length();i++){
                JSONObject e=catalog.getJSONObject(i);
                String id=e.optString("id","");
                int kind=e.optInt("kind",-1);
                long version=e.optLong("version",-1);
                if(kind==2)continue; // APK is owned exclusively by ProductUpdateManager.
                if(kind<0||kind>1||!id.matches("[A-Za-z0-9_.-]{1,128}")||version<=0)
                    throw new SecurityException("invalid module catalog candidate");
                if(!ids.add(id))throw new SecurityException("duplicate module artifact");
                long installed=versions.getLong(id,0);
                if(version>installed||(version==installed&&id.equals("postlain.startup")&&LauncherdataStore.verified(activity,id,65536,false)==null))queue.add(new Candidate(id,version));
            }
            activity.runOnUiThread(()->installNext(queue,0,platformAbi));
        }catch(Exception ex){
            Log.w(TAG,"catalog check deferred: "+safe(ex));
            finish();
        }
    }

    private void installNext(ArrayList<Candidate> queue,int index,long platformAbi){
        if(index>=queue.size()){finish();return;}
        Candidate c=queue.get(index);
        SharedPreferences versions=activity.getSharedPreferences(PREFS,Activity.MODE_PRIVATE);
        long current=versions.getLong(c.id,0);
        distribution.install(c.id,current==c.version?current-1:current,platformAbi,c.version,(ok,reason)->{
            if(ok){
                // Persist only after the complete native verification/activation transaction.
                versions.edit().putLong(c.id,c.version).apply();
                Log.i(TAG,"updated "+c.id+" to "+c.version);
            }else{
                // A failed artifact remains on the previous active version and must not
                // prevent independent artifacts from updating.
                Log.w(TAG,"update deferred for "+c.id+": "+reason);
            }
            installNext(queue,index+1,platformAbi);
        });
    }

    Runnable onComplete;
    private synchronized void finish(){
        running.set(false);
        activity.runOnUiThread(()->{if(onComplete!=null)onComplete.run();});
    }
    private static String safe(Exception ex){
        String s=ex.getMessage();
        return s==null?ex.getClass().getSimpleName():s;
    }
}
