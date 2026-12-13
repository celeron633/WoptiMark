// @category Wopti
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.Function;
import java.io.*;
public class Bench extends GhidraScript {
 public void run() throws Exception {
  String[] names={"606780 LensMotion","605070 LightDraw","605284 LightMotion","60532c LightIdle","604f14 LightFrame","605934 FloatBits","605940 LensTexture","604f5c LightView","605bc4 LensSetup","606184 BumpRender","40845c Ellipse","42eb58 CanvasShape","408c44 WindowScroll","408dbc WindowUpdate","510ed4 EncodeImage","510f70 DecodeImage","6bc05c RunBench","6bbfcc Normal","6bb5fc SinglePi","6401b8 WorkerPi","63eb9c DiskRead","63edc0 DiskWrite","63e52c ReadRound","63e844 WriteRound","5fee00 Pixel","6bb3c4 Capture","606978 D3DTimer","60553c InitD3D","640144 PiCreate","403488 RoundEven","403494 Truncate","4080d4 TickCount","407f54 LikelyFlushBuffers","6bd9b5 DisplayScore","6bdcaa CombineDisplay","6bdeaf CombineTotal","6bd298 CombineDisk","6bc9ba CombineCPU","4082fc WriteBlock","4081ec ReadBlock","4065d8 Multiply64","406620 Divide64","40699c HighIndex","40d470 StrToInt","40f9ac StrToFloat"};
  for(String s:names){
   String[] pair=s.split(" ");
   var a=toAddr(Long.parseLong(pair[0],16));
   disassemble(a);
   Function f=getFunctionAt(a);
   if(f==null) f=createFunction(a,pair[1]);
   if(f!=null) f.setName(pair[1],ghidra.program.model.symbol.SourceType.USER_DEFINED);
  }
  String[] data={"6be100 PiDigits","6be104 PiScale","6be114 Pi1Weight","6be118 Pi4Weight","6be12c CpuLimit","6be20c DiskDivisor","6be210 DiskLimit","6be234 Ten","6be27c TotalLimit","6be280 MissingDisplayAdjustment","6bc04c PiExtended","6bc058 NormalDivisor","63e838 DiskScaleRead","63eb90 DiskScaleWrite","63eda0 ReadDivisor","63efc4 WriteDivisor","7252f4 ReferenceMachines","725510 ReferenceCPU","72560c ReferenceDisk","73f590 BlockBytes","73f594 FileBytes"};
  for(String item:data){
    String[] kv=item.split(" ");
    var addr=toAddr(Long.parseLong(kv[0],16));
    createLabel(addr,kv[1],true);
    if(currentProgram.getListing().getDefinedDataAt(addr)!=null)continue;
    if(kv[1].startsWith("DiskScale")||kv[1].equals("PiExtended")) createData(addr,ghidra.program.model.data.Float10DataType.dataType);
    else if(addr.getOffset()<0x700000) createData(addr,ghidra.program.model.data.FloatDataType.dataType);
  }
  for(int i=0;i<242;i++){
    var a=toAddr(0x7252f4L+4*i);
    if(currentProgram.getListing().getDefinedDataAt(a)==null) createData(a,ghidra.program.model.data.PointerDataType.dataType);
  }
  for(long start:new long[]{0x605378L,0x605a50L,0x605934L,0x604f80L,0x606778L,0x60528aL,0x605b00L,0x606590L,0x605640L,0x6bd9c9L,0x6bc9baL,0x63e740L}){
    try(PrintWriter out=new PrintWriter(new File(getScriptArgs()[0],Long.toHexString(start)+".txt"))){
      var it=currentProgram.getListing().getInstructions(toAddr(start),true);
      for(int j=0;j<110 && it.hasNext();j++){
        var ins=it.next();
        out.println(ins.getAddress()+" "+ins);
      }
    }
  }
  DecompInterface d=new DecompInterface();
  d.openProgram(currentProgram);
  for(String s:names){
   String[] pair=s.split(" ");
   Function f=getFunctionAt(toAddr(Long.parseLong(pair[0],16)));
   if(f==null) continue;
   var r=d.decompileFunction(f,60,monitor);
   if(r.decompileCompleted())try(PrintWriter out=new PrintWriter(new File(getScriptArgs()[0],pair[1]+".c"))){out.println(r.getDecompiledFunction().getC());}
  }
  d.dispose();
 }
}
