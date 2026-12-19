package com.jide.tvcontrol
import android.content.Context
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.launch

@Composable
fun UniversalHubScreen(context:Context,onTv:(RemoteKey)->Unit,onPowerOn:()->Unit,onAc:(AcProtocol,AcState)->Unit){
 val prefs=remember{context.getSharedPreferences("jide_universal",0)}
 val scope=rememberCoroutineScope()
 val hub=remember{UniversalIrHub(context)}
 var tab by remember{mutableStateOf("TV")}
 var protocol by remember{mutableStateOf(AcProtocol.COOLIX)}
 var state by remember{mutableStateOf(AcState(power=prefs.getBoolean("ac_power",false),temperature=prefs.getInt("ac_temp",22)))}
 var codes by remember{mutableStateOf(emptyList<IrCodeEntity>())}
 var label by remember{mutableStateOf("")}
 var carrier by remember{mutableStateOf("38000")}
 var raw by remember{mutableStateOf("")}
 LaunchedEffect(tab){if(tab=="CUSTOM")codes=runCatching{hub.database.codes().all()}.getOrDefault(emptyList())}
 fun update(s:AcState){state=s;prefs.edit().putBoolean("ac_power",s.power).putInt("ac_temp",s.temperature).putString("ac_mode",s.mode.name).putString("ac_fan",s.fan.name).putBoolean("ac_swing",s.swing).apply()}
 Card(Modifier.fillMaxWidth(),colors=CardDefaults.cardColors(containerColor=Color(0xFF142238)),shape=RoundedCornerShape(22.dp)){
  Column(Modifier.padding(14.dp),verticalArrangement=Arrangement.spacedBy(10.dp)){
   Row(verticalAlignment=Alignment.CenterVertically){Text("UNIVERSAL IR HUB",fontWeight=FontWeight.Black,color=Color.White,modifier=Modifier.weight(1f));Text(if(hub.hasEmitter())"IR READY" else "NO IR",color=Color(0xFF48E0D0),fontSize=10.sp)}
   Row(horizontalArrangement=Arrangement.spacedBy(4.dp)){listOf("TV","AC","AUDIO","CUSTOM").forEach{FilterChip(selected=tab==it,onClick={tab=it},label={Text(it,fontSize=10.sp)})}}
   when(tab){
    "TV"->{Text("TV remote",color=Color.LightGray);Row{Button(onClick=onPowerOn,modifier=Modifier.weight(1f)){Text("POWER ON")};OutlinedButton(onClick={onTv(RemoteKey.POWER)},modifier=Modifier.weight(1f)){Text("POWER OFF")}}}
    "AC"->{
     Row(verticalAlignment=Alignment.CenterVertically){Text("AIR CONDITIONER",color=Color(0xFF48E0D0),modifier=Modifier.weight(1f));Switch(state.power,{update(state.copy(power=it))})}
     Column(Modifier.fillMaxWidth().background(Color(0xFF0A1728),RoundedCornerShape(18.dp)).padding(12.dp),horizontalAlignment=Alignment.CenterHorizontally){
      Text("TARGET TEMPERATURE",fontSize=10.sp,color=Color.Gray)
      Text(state.temperature.toString()+"°",fontSize=58.sp,color=Color.White,fontWeight=FontWeight.Light)
      Slider(state.temperature.toFloat(),{update(state.copy(temperature=it.toInt().coerceIn(16,30)))},valueRange=16f..30f,steps=13)
      Row{Text("16°C",color=Color.Gray);Spacer(Modifier.weight(1f));Text("30°C",color=Color.Gray)}
     }
     Text("MODE",color=Color.Gray,fontSize=10.sp)
     Row {AcMode.values().forEach{FilterChip(selected=state.mode==it,onClick={update(state.copy(mode=it))},label={Text(it.name,fontSize=9.sp)})}}
     Text("FAN SPEED",color=Color.Gray,fontSize=10.sp)
     Row {AcFan.values().forEach{FilterChip(selected=state.fan==it,onClick={update(state.copy(fan=it))},label={Text(it.name,fontSize=9.sp)})}}
     Row(verticalAlignment=Alignment.CenterVertically){Text("SWING",color=Color.White,modifier=Modifier.weight(1f));Switch(state.swing,{update(state.copy(swing=it))})}
     Row {AcProtocol.values().forEach{FilterChip(selected=protocol==it,onClick={protocol=it},label={Text(it.name,fontSize=9.sp)})}}
     Button(onClick={onAc(protocol,state)},modifier=Modifier.fillMaxWidth()){Text("SEND FULL AC STATE")}
    }
    "AUDIO"->{Text("AUDIO / SOUNDBAR",color=Color(0xFF48E0D0));Row{Button(onClick={onTv(RemoteKey.POWER)},modifier=Modifier.weight(1f)){Text("POWER")};OutlinedButton(onClick={onTv(RemoteKey.VOLUME_DOWN)},modifier=Modifier.weight(1f)){Text("VOL −")};OutlinedButton(onClick={onTv(RemoteKey.VOLUME_UP)},modifier=Modifier.weight(1f)){Text("VOL +")}};Row{OutlinedButton(onClick={onTv(RemoteKey.MUTE)},modifier=Modifier.weight(1f)){Text("MUTE")};OutlinedButton(onClick={onTv(RemoteKey.INPUT)},modifier=Modifier.weight(1f)){Text("INPUT")}}}
    else->{
     OutlinedTextField(label,{label=it},Modifier.fillMaxWidth(),label={Text("Custom button label")},singleLine=true)
     OutlinedTextField(carrier,{carrier=it},Modifier.fillMaxWidth(),label={Text("Carrier Hz")},singleLine=true)
     OutlinedTextField(raw,{raw=it},Modifier.fillMaxWidth(),label={Text("Raw pulse timings µs, comma-separated")})
     Button(onClick={scope.launch {
      val values=raw.split(Regex("[,\\s]+")).filter{it.isNotBlank()}.mapNotNull{it.toIntOrNull()}
      val hz=carrier.toIntOrNull()
      if(label.isNotBlank()&&hz!=null&&hz in 20000..60000&&values.isNotEmpty()&&values.size%2==0){
       hub.database.codes().insert(IrCodeEntity(label=label,protocol="RAW",carrierHz=hz,rawTimings=values.joinToString(",")))
       codes=hub.database.codes().all();label="";raw=""
      }
     }},modifier=Modifier.fillMaxWidth()){Text("SAVE IR CODE")}
     codes.forEach{code->Row(verticalAlignment=Alignment.CenterVertically){Text(code.label,color=Color.White,modifier=Modifier.weight(1f));TextButton(onClick={scope.launch{runCatching{hub.sendCode(code)}}}){Text("SEND")};IconButton(onClick={scope.launch{hub.database.codes().delete(code);codes=hub.database.codes().all()}}){Icon(Icons.Default.Delete,null)}}}
    }
   }
   Divider(color=Color(0xFF344A65))
   Text("ONE-TAP MACROS",color=Color(0xFF48E0D0),fontWeight=FontWeight.Bold,fontSize=11.sp)
   Row(horizontalArrangement=Arrangement.spacedBy(8.dp)){
    AssistChip(onClick={onTv(RemoteKey.POWER);onAc(protocol,state.copy(power=false))},label={Text("ALL OFF")},leadingIcon={Icon(Icons.Default.PowerSettingsNew,null)})
    AssistChip(onClick={onPowerOn();onAc(protocol,AcState(true,AcMode.COOL,22,AcFan.AUTO,false))},label={Text("MOVIE MODE")},leadingIcon={Icon(Icons.Default.Movie,null)})
   }
  }
 }
}
