param([string]$Dll,[string]$Source,[string]$Crash)
$ErrorActionPreference='Stop'
$b=[IO.File]::ReadAllBytes($Dll)
$nt=[BitConverter]::ToInt32($b,0x3c)
$n=[BitConverter]::ToUInt16($b,$nt+6)
$opt=[BitConverter]::ToUInt16($b,$nt+20)
function Offset([uint32]$r) {
    for($i=0;$i -lt $n;$i++) {
        $s=$nt+24+$opt+$i*40
        $va=[BitConverter]::ToUInt32($b,$s+12)
        $size=[BitConverter]::ToUInt32($b,$s+8)
        if($r -ge $va -and $r -lt ($va+$size)) {
            return [int]($r-$va+[BitConverter]::ToUInt32($b,$s+20))
        }
    }
    throw 'RVA outside file sections'
}
$base=[BitConverter]::ToUInt64($b,$nt+24+24)
$table=Offset 0x654D50
$expected=@(0x2AE5E0,0,0,0x3BD770,0,0x3BD7F0,0,0x3BD830,0x3BD840,0x3BD890,0x3BD8C0,0x3BD930,0,0)
for($i=0;$i -lt 14;$i++) {
    if([BitConverter]::ToUInt64($b,$table+$i*8) -ne $base+$expected[$i]) { throw "Unexpected slot $i" }
}
$call=Offset 0x2AE5EF
if($b[$call] -ne 0xFF -or $b[$call+1] -ne 0x15){throw 'Expected RIP-relative indirect call not found'}
$target=$base+0x2AE5EF+6+[BitConverter]::ToInt32($b,$call+2)
if($target -ne $base){throw 'Destructor does not call through module header'}
$bad=[BitConverter]::ToUInt64($b,0)
$crashText=Get-Content -LiteralPath $Crash -Raw
if($crashText -notmatch 'at 0x([0-9A-Fa-f]+)'){throw 'Crash target not found'}
if([Convert]::ToUInt64($Matches[1],16) -ne $bad){throw 'Crash target differs from DLL header value'}
$src=Get-Content -LiteralPath $Source -Raw
if($src -notmatch 'array<std::size_t, 7> indices\{ 0, 1, 2, 4, 6, 0xC, 0xD \}'){throw 'Destructor and six invalid overrides are not all covered'}
if($src -notmatch 'reinterpret_cast<void\*>\(base \+ expected\[indices\[installed\]\]\)'){throw 'Per-slot original pointer missing'}
'PASS: all 14 original b7 vtable entries verified; destructor indirect call reads PE header; header value exactly matches new crash target; 0.3.2 covers destructor plus six zero-RVA slots and retains per-slot rollback. This is static verification, not a game execution test.'
'Header/crash target: 0x{0:X16}' -f $bad
'Unaffected slots 3/5/7/8/9/A/B were disassembled: native-base-material delegation or constant lighting type; no PE-header call found in those wrappers.'
'Game-side methods reached by those wrappers remain untested.'
