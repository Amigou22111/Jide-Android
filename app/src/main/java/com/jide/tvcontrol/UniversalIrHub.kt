package com.jide.tvcontrol
import android.content.Context
import android.hardware.ConsumerIrManager
import androidx.room.*
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

@Entity(tableName="ir_codes")
data class IrCodeEntity(@PrimaryKey(autoGenerate=true) val id:Long=0,val label:String,val protocol:String,val carrierHz:Int,val rawTimings:String,val rawHex:String="")
@Dao interface IrCodeDao {
 @Query("SELECT * FROM ir_codes ORDER BY label") suspend fun all():List<IrCodeEntity>
 @Insert suspend fun insert(code:IrCodeEntity):Long
 @Delete suspend fun delete(code:IrCodeEntity)
}
@Database(entities=[IrCodeEntity::class],version=1,exportSchema=false)
abstract class IrCodeDatabase:RoomDatabase(){
 abstract fun codes():IrCodeDao
 companion object {
  @Volatile private var instance:IrCodeDatabase?=null
  fun get(c:Context):IrCodeDatabase=instance?: synchronized(this){instance?:Room.databaseBuilder(c.applicationContext,IrCodeDatabase::class.java,"jide_ir_codes.db").build().also{instance=it}}
 }
}
enum class AcMode { AUTO, COOL, HEAT, FAN, DRY }
enum class AcFan { AUTO, LOW, MEDIUM, HIGH }
enum class AcProtocol { COOLIX, GREE, DAIKIN }
data class AcState(val power:Boolean=false,val mode:AcMode=AcMode.COOL,val temperature:Int=22,val fan:AcFan=AcFan.AUTO,val swing:Boolean=false){
 fun normalized()=copy(temperature=temperature.coerceIn(16,30))
}
object AcFrameEncoder {
 private fun bits(v:Long,n:Int)=(0 until n).map{((v ushr (n-1-it)) and 1L)!=0L}
 private fun pulse(b:List<Boolean>,hm:Int,hs:Int,bm:Int,z:Int,o:Int,footer:Int=bm):IntArray{
  val out=ArrayList<Int>(b.size*2+3);out+=hm;out+=hs;b.forEach{out+=bm;out+=if(it)o else z};out+=footer;return out.toIntArray()
 }
 fun encode(p:AcProtocol,input:AcState):IntArray {val s=input.normalized();return when(p){AcProtocol.COOLIX->coolix(s);AcProtocol.GREE->gree(s);AcProtocol.DAIKIN->daikin(s)}}
 private fun coolix(s:AcState):IntArray{
  val m=when(s.mode){AcMode.AUTO->4;AcMode.COOL->0;AcMode.HEAT->3;AcMode.FAN->6;AcMode.DRY->2}
  val f=when(s.fan){AcFan.AUTO->0;AcFan.LOW->1;AcFan.MEDIUM->2;AcFan.HIGH->3}
  val v=(0xB2L shl 16) or ((if(s.power)1L else 0L) shl 15) or (m.toLong() shl 12) or ((s.temperature-16).toLong() shl 8) or (f.toLong() shl 6) or (if(s.swing)0x20L else 0L) or 8L
  return pulse(bits(v,24),4500,4500,560,560,1690)
 }
 private fun gree(s:AcState):IntArray{
  val m=when(s.mode){AcMode.AUTO->0;AcMode.COOL->1;AcMode.DRY->2;AcMode.FAN->3;AcMode.HEAT->4}
  val f=when(s.fan){AcFan.AUTO->0;AcFan.LOW->1;AcFan.MEDIUM->2;AcFan.HIGH->3}
  val b=byteArrayOf(0,9,((if(s.power)128 else 0) or (m shl 4) or (s.temperature-16)).toByte(),((f shl 5) or (if(s.swing)64 else 0) or 16).toByte(),80,0,0,0)
  b[7]=(b.take(7).sumOf{it.toInt() and 15} and 15).toByte()
  return pulse(b.flatMap{bits(it.toLong() and 255,8)},9000,4500,620,540,1600,620)
 }
 private fun daikin(s:AcState):IntArray{
  val m=when(s.mode){AcMode.AUTO->0;AcMode.DRY->2;AcMode.COOL->3;AcMode.HEAT->4;AcMode.FAN->6}
  val f=when(s.fan){AcFan.AUTO->10;AcFan.LOW->3;AcFan.MEDIUM->5;AcFan.HIGH->7}
  val b=ByteArray(35);byteArrayOf(0x11,0xDA.toByte(),0x27,0,0xC5.toByte(),0,0,0xD7.toByte()).copyInto(b)
  b[8]=0x11;b[9]=0xDA.toByte();b[10]=0x27;b[12]=if(s.power)1 else 0
  b[13]=((m shl 4) or (s.temperature-10)).toByte();b[14]=((f shl 4) or (if(s.swing)8 else 0)).toByte()
  b[34]=(b.sliceArray(0..33).sumOf{it.toInt() and 255} and 255).toByte()
  return pulse(b.flatMap{bits(it.toLong() and 255,8)},3500,1750,430,430,1300,430)
 }
}
class UniversalIrHub(private val context:Context){
 val database=IrCodeDatabase.get(context)
 fun hasEmitter()=(context.getSystemService(Context.CONSUMER_IR_SERVICE) as? ConsumerIrManager)?.hasIrEmitter()==true
 suspend fun transmit(carrier:Int,timings:IntArray)=withContext(Dispatchers.IO){
  require(carrier in 20000..60000);require(timings.isNotEmpty()&&timings.size%2==0&&timings.all{it in 1..100000})
  val ir=context.getSystemService(Context.CONSUMER_IR_SERVICE) as? ConsumerIrManager?:error("Consumer IR unavailable")
  check(ir.hasIrEmitter()){"No IR emitter on this device"};ir.transmit(carrier,timings)
 }
 suspend fun sendAc(protocol:AcProtocol,state:AcState)=transmit(38000,AcFrameEncoder.encode(protocol,state))
 suspend fun sendCode(code:IrCodeEntity){val t=code.rawTimings.split(Regex("[,\\s]+")).filter{it.isNotBlank()}.map{it.toInt()}.toIntArray();transmit(code.carrierHz,t)}
}
