package com.jide.tvcontrol

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import kotlinx.coroutines.channels.awaitClose
import kotlinx.coroutines.flow.callbackFlow

class TvDiscovery(context: Context) {
    private val manager = context.getSystemService(Context.NSD_SERVICE) as NsdManager
    fun discover() = callbackFlow {
        val types = listOf(
            "_webos-second-screen._tcp.",
            "_samsungmsf._tcp.",
            "_androidtvremote2._tcp."
        )
        val listeners = mutableListOf<NsdManager.DiscoveryListener>()
        types.forEach { type ->
            val listener = object : NsdManager.DiscoveryListener {
                override fun onDiscoveryStarted(serviceType: String) {}
                override fun onServiceFound(service: NsdServiceInfo) {
                    manager.resolveService(service, object : NsdManager.ResolveListener {
                        override fun onResolveFailed(info: NsdServiceInfo, errorCode: Int) {}
                        override fun onServiceResolved(info: NsdServiceInfo) {
                            val brand = when (type) {
                                "_webos-second-screen._tcp." -> TvBrand.LG_WEBOS
                                "_samsungmsf._tcp." -> TvBrand.SAMSUNG_TIZEN
                                else -> TvBrand.ANDROID_TV
                            }
                            val port = when (brand) {
                                TvBrand.LG_WEBOS -> 3001
                                TvBrand.SAMSUNG_TIZEN -> 8002
                                else -> info.port
                            }
                            trySend(TvDevice(info.serviceName, info.host.hostAddress ?: return, port, brand))
                        }
                    })
                }
                override fun onServiceLost(service: NsdServiceInfo) {}
                override fun onDiscoveryStopped(serviceType: String) {}
                override fun onStartDiscoveryFailed(serviceType: String, errorCode: Int) {
                    runCatching { manager.stopServiceDiscovery(this) }
                }
                override fun onStopDiscoveryFailed(serviceType: String, errorCode: Int) {}
            }
            listeners += listener
            runCatching { manager.discoverServices(type, NsdManager.PROTOCOL_DNS_SD, listener) }
        }
        awaitClose { listeners.forEach { runCatching { manager.stopServiceDiscovery(it) } } }
    }
}
