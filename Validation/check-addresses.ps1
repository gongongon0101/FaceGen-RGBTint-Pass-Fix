param([Parameter(Mandatory=$true)][string]$Database,[Parameter(Mandatory=$true)][ulong[]]$Ids)
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
public static class AddressCheck {
    static ulong Decode(BinaryReader r, int type, ulong previous) {
        switch(type) {
            case 0: return r.ReadUInt64();
            case 1: return previous+1;
            case 2: return previous+r.ReadByte();
            case 3: return previous-r.ReadByte();
            case 4: return previous+r.ReadUInt16();
            case 5: return previous-r.ReadUInt16();
            case 6: return r.ReadUInt16();
            case 7: return r.ReadUInt32();
            default: throw new Exception("Invalid encoding");
        }
    }
    public static string Read(string path, ulong[] ids) {
        using(var r=new BinaryReader(File.OpenRead(path))) {
            int format=r.ReadInt32();
            if(format!=1 && format!=2 && format!=5) throw new Exception("Unexpected database format");
            var version=new int[]{r.ReadInt32(),r.ReadInt32(),r.ReadInt32(),r.ReadInt32()};
            int nameLength=format==5 ? 64 : r.ReadInt32();
            string name=Encoding.UTF8.GetString(r.ReadBytes(nameLength)).TrimEnd('\0');
            int pointerSize=r.ReadInt32(); if(format==5) r.ReadInt32(); int count=r.ReadInt32();
            if(pointerSize!=8) throw new Exception("Unexpected pointer size");
            var found=new Dictionary<ulong,ulong>();
            ulong prevId=0,prevOffset=0;
            for(int i=0;i<count;i++) {
                if(format==5) { ulong value=r.ReadUInt32(); if(Array.IndexOf(ids,(ulong)i)>=0) found.Add((ulong)i,value); continue; }
                int type=r.ReadByte();
                ulong id=Decode(r,type&15,prevId);
                bool scaled=(type&128)!=0;
                ulong offset=Decode(r,(type>>4)&7,scaled?prevOffset/8:prevOffset);
                if(scaled) offset*=8;
                if(Array.IndexOf(ids,id)>=0) found.Add(id,offset);
                prevId=id;prevOffset=offset;
            }
            var result=new StringBuilder("Runtime="+string.Join(".",version)+" executable="+name+" format="+format+" entries="+count+"\n");
            foreach(ulong id in ids) {
                if(!found.ContainsKey(id) || found[id]==0) throw new Exception("Missing ID "+id);
                result.AppendLine("ID="+id+" RVA=0x"+found[id].ToString("X"));
            }
            result.AppendLine("PASS: required IDs exist with nonzero RVAs; this does not verify live game vtable contents.");
            return result.ToString();
        }
    }
}
'@
[AddressCheck]::Read((Resolve-Path -LiteralPath $Database).Path,$Ids)


