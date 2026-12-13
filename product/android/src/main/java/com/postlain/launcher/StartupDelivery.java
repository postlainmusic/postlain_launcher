package com.postlain.launcher;

/** Delivery namespace only: does not change Foundation or Platform ABI. */
final class StartupDelivery {
    static final String LEGACY="postlain.startup";
    static final String CURRENT="postlain.startup.host1";
    static final long DELIVERY_ABI=2;
    static boolean isStartup(String id){return LEGACY.equals(id)||CURRENT.equals(id);}
    static long compatibility(String id,long platformAbi){return CURRENT.equals(id)?DELIVERY_ABI:platformAbi;}
    private StartupDelivery(){}
}
