package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.widget.*;
import org.json.*;

final class ModuleScreen {
    private final Activity host;
    private final JSONArray pages;
    private final JSONObject layout;
    private final GradientDrawable background;
    private final TextView fallback;

    static void open(Activity host,String document,TextView fallback){
        try { new ModuleScreen(host,new JSONObject(document),fallback).show(0); }
        catch(JSONException | IllegalArgumentException error){
            fallback.setText("Module không tương thích. Chạm để kiểm tra cập nhật.");
            host.setContentView(fallback);
        }
    }

    private ModuleScreen(Activity host,JSONObject root,TextView fallback)throws JSONException{
        this.host=host;
        this.fallback=fallback;
        if(!"postlain.startup.v1".equals(root.getString("schema")) ||
           !"postlain.startup".equals(root.getString("id")) ||
           root.getInt("contract_version")!=1)throw new JSONException("contract");
        pages=root.getJSONArray("sequence");
        if(pages.length()<1||pages.length()>32)throw new JSONException("sequence");
        for(int i=0;i<pages.length();i++)pages.getJSONObject(i);
        layout=root.getJSONObject("layout");
        JSONArray palette=root.getJSONObject("background").getJSONArray("palette");
        if(palette.length()<2||palette.length()>16)throw new JSONException("palette");
        int[] colors=new int[palette.length()];
        for(int i=0;i<colors.length;i++)colors[i]=Color.parseColor(palette.getString(i));
        background=new GradientDrawable(GradientDrawable.Orientation.TL_BR,colors);
    }

    private int dp(int n){return Math.round(n*host.getResources().getDisplayMetrics().density);}
    private void label(LinearLayout box,String value,int size){
        if(value.isEmpty())return;
        TextView t=new TextView(host);
        t.setText(value);
        t.setTextSize(size);
        t.setTextColor(Color.WHITE);
        t.setGravity(Gravity.CENTER);
        t.setPadding(0,dp(12),0,dp(12));
        box.addView(t);
    }

    private void show(int index){
        JSONObject page=pages.optJSONObject(index);
        ScrollView scroll=new ScrollView(host);
        scroll.setFillViewport(true);
        scroll.setBackground(background);
        LinearLayout box=new LinearLayout(host);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        int x=dp(Math.max(8,Math.min(48,layout.optInt("safe_horizontal_inset_dp",24))));
        int y=dp(Math.max(8,Math.min(64,layout.optInt("safe_vertical_inset_dp",24))));
        box.setPadding(x,y,x,y);
        String image=page.optString("image_asset","");
        if(!image.isEmpty()){
            ImageView view=new ImageView(host);
            view.setAdjustViewBounds(true);
            view.setMaxHeight(dp(320));
            view.setContentDescription(page.optString("image_description",""));
            box.addView(view);
            android.os.AsyncTask.THREAD_POOL_EXECUTOR.execute(()->{
                byte[] bytes=LauncherdataStore.asset(host,image,8388608);
                if(bytes==null)return;
                android.graphics.BitmapFactory.Options opts=new android.graphics.BitmapFactory.Options();
                opts.inJustDecodeBounds=true;
                android.graphics.BitmapFactory.decodeByteArray(bytes,0,bytes.length,opts);
                if(opts.outWidth<=0||opts.outHeight<=0||opts.outWidth>8192||opts.outHeight>8192)return;
                opts.inJustDecodeBounds=false;
                opts.inSampleSize=1;
                while(Math.max(opts.outWidth,opts.outHeight)/opts.inSampleSize>1536)opts.inSampleSize*=2;
                android.graphics.Bitmap bitmap=android.graphics.BitmapFactory.decodeByteArray(bytes,0,bytes.length,opts);
                host.runOnUiThread(()->{if(!host.isDestroyed()&&view.isAttachedToWindow())view.setImageBitmap(bitmap);});
            });
        }
        label(box,page.optString("mark"),48);
        label(box,page.optString("title"),25);
        label(box,page.optString("body"),18);
        Button next=new Button(host);
        // Never synthesize authentication or execute actions supplied by data.
        if("google_sign_in".equals(page.optString("action")) && host instanceof PostlainActivity){
            next.setText(page.optString("action_label","Google"));
            next.setOnClickListener(v->((PostlainActivity)host).authenticateModuleAction(()->{
                if(index+1<pages.length())show(index+1);
                else host.setContentView(fallback);
            }));
        }else if(page.has("action")||"identity".equals(page.optString("state"))){
            label(box,"Lõi chưa hỗ trợ thao tác này.",16);
            next.setText("Trạng thái cập nhật");
            next.setOnClickListener(v->host.setContentView(fallback));
        }else{
            next.setText(page.optString("prompt_touch","Tiếp tục"));
            next.setOnClickListener(v->{
                if(index+1<pages.length())show(index+1);
                else host.setContentView(fallback);
            });
        }
        box.addView(next);
        scroll.addView(box);
        host.setContentView(scroll);
    }
}
