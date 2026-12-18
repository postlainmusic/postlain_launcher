package com.postlain.launcher;

import android.app.*;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.text.Normalizer;

/** Session-scoped local search. No query or application inventory leaves Android. */
final class Discovery {
    private final Activity host;
    private final boolean vi,games;
    private final ArrayList<Item> all=new ArrayList<>(),shown=new ArrayList<>();
    private final AlertDialog dialog;
    private final EditText input;
    private final BaseAdapter adapter;
    private final TextView status;
    private final ListView list;
    private String category="";
    private final LinearLayout tabs;
    private final LinkedHashSet<String> tags=new LinkedHashSet<>();
    private final android.util.LruCache<String,Drawable> art=new android.util.LruCache<>(40);
    private static String fold(String s){
        return Normalizer.normalize(s,Normalizer.Form.NFD).replaceAll("\\p{M}+","")
            .toLowerCase(Locale.ROOT).replace('đ','d').trim();
    }
    private static final class Item {
        final String title,kind,pkg,index;
        final Runnable go;
        Item(String title,String kind,String pkg,String aliases,Runnable go){
            this.title=title;this.kind=kind;this.pkg=pkg;this.go=go;
            index=fold(title+" "+kind+" "+pkg+" "+aliases);
        }
    }
    private int dp(int v){return Math.round(host.getResources().getDisplayMetrics().density*v);}
    private String l(String en,String vn){return vi?vn:en;}
    private GradientDrawable shape(int color,int radius){
        GradientDrawable bg=new GradientDrawable();bg.setColor(color);bg.setCornerRadius(dp(radius));return bg;
    }
    private TextView label(String s,int sp,int color){
        TextView t=new TextView(host);t.setText(s);t.setTextSize(sp);t.setTextColor(color);
        t.setSingleLine();t.setEllipsize(android.text.TextUtils.TruncateAt.END);return t;
    }
    Discovery(Activity host,boolean vi,boolean games){
        this.host=host;this.vi=vi;this.games=games;
        LinearLayout body=new LinearLayout(host);body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(16),dp(12),dp(16),dp(8));
        LinearLayout top=new LinearLayout(host);top.setGravity(Gravity.CENTER_VERTICAL);
        input=new EditText(host);input.setSingleLine();input.setTextSize(17);
        input.setHint(games?l("Game or system","Trò chơi hoặc hệ máy"):l("Apps, files, notes, actions","Ứng dụng, tệp, ghi chú, thao tác"));
        input.setBackground(shape(0xff232f47,19));input.setPadding(dp(15),0,dp(12),0);
        input.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH);
        top.addView(input,new LinearLayout.LayoutParams(0,dp(48),1));
        TextView cancel=label(l("Close","Đóng"),14,0xffcddaff);cancel.setGravity(Gravity.CENTER);cancel.setFocusable(true);
        top.addView(cancel,new LinearLayout.LayoutParams(dp(64),dp(48)));
        body.addView(top);
        HorizontalScrollView strip=new HorizontalScrollView(host);strip.setHorizontalScrollBarEnabled(false);
        tabs=new LinearLayout(host);strip.addView(tabs);body.addView(strip);
        status=label("",12,0xffb9c7e8);status.setGravity(Gravity.CENTER_VERTICAL);
        body.addView(status,new LinearLayout.LayoutParams(-1,dp(22)));
        list=new ListView(host);list.setDivider(null);list.setClipToPadding(false);
        body.addView(list,new LinearLayout.LayoutParams(-1,0,1));
        adapter=new BaseAdapter(){
            public int getCount(){return shown.size();}
            public Item getItem(int i){return shown.get(i);}
            public long getItemId(int i){return i;}
            public View getView(int i,View reusable,ViewGroup parent){
                Item item=getItem(i);
                LinearLayout row;
                if(reusable==null){
                    row=new LinearLayout(host);row.setGravity(Gravity.CENTER_VERTICAL);row.setMinimumHeight(dp(57));
                    row.setPadding(dp(3),dp(4),dp(3),dp(4));
                    row.addView(new ImageView(host),new LinearLayout.LayoutParams(dp(36),dp(36)));
                    TextView name=label("",16,Color.WHITE);name.setPadding(dp(12),0,dp(6),0);
                    row.addView(name,new LinearLayout.LayoutParams(0,-2,1));
                    TextView kind=label("",12,0xffbacaf3);kind.setMaxWidth(dp(110));row.addView(kind);
                }else row=(LinearLayout)reusable;
                ImageView icon=(ImageView)row.getChildAt(0);
                Drawable d=item.pkg.isEmpty()?null:art.get(item.pkg);
                if(d==null&&!item.pkg.isEmpty())try{
                    d=host.getPackageManager().getApplicationIcon(item.pkg);art.put(item.pkg,d);
                }catch(Exception ignored){}
                icon.setBackground(null);icon.setPadding(0,0,0,0);icon.clearColorFilter();
                if(d!=null)icon.setImageDrawable(d);
                else{
                    icon.setBackground(shape(0xff283550,12));icon.setPadding(dp(7),dp(7),dp(7),dp(7));
                    icon.setImageResource(item.kind.equals(l("Actions","Thao tác"))?android.R.drawable.ic_menu_manage:
                        item.kind.equals(l("Notes","Ghi chú"))?android.R.drawable.ic_menu_edit:android.R.drawable.ic_menu_agenda);
                    icon.setColorFilter(0xffc9d7ff);
                }
                ((TextView)row.getChildAt(1)).setText(item.title);
                ((TextView)row.getChildAt(2)).setText(item.kind);return row;
            }
        };
        list.setAdapter(adapter);list.setOnItemClickListener((v,row,i,id)->open(i));
        input.addTextChangedListener(new android.text.TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){}
            public void afterTextChanged(android.text.Editable text){filter();}
        });
        input.setOnEditorActionListener((v,id,e)->{
            if(id==android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH){open(0);return true;}return false;
        });
        dialog=new AlertDialog.Builder(host).setView(body).create();
        cancel.setOnClickListener(v->dialog.dismiss());
    }
    private void open(int i){
        if(i<0||i>=shown.size()||!dialog.isShowing())return;
        Item item=shown.get(i);dialog.dismiss();item.go.run();
    }
    void add(String title,String kind,String pkg,String aliases,Runnable go){
        tags.add(kind);all.add(new Item(title,kind,pkg,aliases,go));
    }
    void update(){
        tabs.removeAllViews();
        ArrayList<String> choices=new ArrayList<>();choices.add("");choices.addAll(tags);
        for(String tag:choices){
            boolean selected=category.equals(tag);
            TextView t=label(tag.isEmpty()?l("All","Tất cả"):tag,13,selected?0xff101728:0xffdfebff);
            t.setGravity(Gravity.CENTER);t.setPadding(dp(14),0,dp(14),0);t.setFocusable(true);
            t.setBackground(shape(selected?0xffd7e4ff:0xff212c43,18));
            t.setOnFocusChangeListener((v,on)->v.setAlpha(on?1f:.87f));
            t.setOnClickListener(v->{category=tag;update();});
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-2,dp(36));
            lp.setMargins(0,dp(10),dp(7),dp(4));tabs.addView(t,lp);
        }
        filter();
    }
    private void filter(){
        String q=fold(input.getText().toString());shown.clear();
        String[] words=q.split("\\s+");
        outer:for(Item item:all){
            if(!category.isEmpty()&&!item.kind.equals(category))continue;
            for(String word:words)if(!item.index.contains(word))continue outer;
            shown.add(item);
        }
        if(!q.isEmpty())shown.sort(Comparator.comparingInt((Item i)->i.index.startsWith(q)?0:1));
        adapter.notifyDataSetChanged();list.setSelection(0);
        status.setText(shown.isEmpty()?l("No matches. Try another name.","Không có kết quả. Thử tên khác."):
            shown.size()+l(" results"," kết quả"));
    }
    void show(){
        update();dialog.show();
        Window w=dialog.getWindow();
        if(w!=null){
            android.util.DisplayMetrics dm=host.getResources().getDisplayMetrics();
            w.setLayout(Math.min(dp(720),Math.round(dm.widthPixels*.965f)),Math.round(dm.heightPixels*.91f));
            w.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        }
        input.requestFocus();
    }
    boolean visible(){return dialog.isShowing();}
    void close(){dialog.dismiss();}
}
