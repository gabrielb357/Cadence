$ErrorActionPreference='Stop'
$groups=@{}
foreach($i in 1..10){$groups[$i]=@()}
foreach($line in Get-Content "$PSScriptRoot\stages.inc"){
 if($line -notmatch '^case (\d+): return ([1-9]|10);$'){throw "Unexpected stage: $line"}
 $groups[[int]$Matches[2]] += [int]$Matches[1]
}
function Get-MarkerColor([int]$code){
 @((37/255),(181/255),($code/255),0.04)
}
function New-Trigger($source,$threshold){
 @{source=$source;threshold=@{threshold_type=$threshold;amount_type='Intensity'}}
}
$base=@{enabled=$true;player=@{combat=$null};map=@{category=@();ids=@();whitelist=$true}}
$pack=[ordered]@{schema='v1';name='Cadence Link';anchor=@{Screen='TopLeft'};pos=@(8,8);opacity=1
 trigger=(New-Trigger @{type='Inherit'} 'Always');filter=$base;animation=$null;layer=0;elements=@()}
foreach($n in 0..10){
 $marker=[ordered]@{name='Link';anchor='Parent';pos=@(($n*6),0);opacity=1;filter=$base;animation=$null
 trigger=(New-Trigger @{type='Always'} 'Always');type='Icon';icon='Empty';size=@(4,4);align='Center'
 tint=@(1,1,1,1);round=0;zoom=1;border_size=1;border_color=(Get-MarkerColor 73)
 duration_bar=$false;duration_text=$false;stacks_text=$false;conditions=@()}
 if($n){
  $marker.name="Attack $n"
  $marker.trigger=New-Trigger @{type='Ability';ids=$groups[$n]} 'Present'
  $marker.border_color=Get-MarkerColor (80+$n)
  $pending=if($n -eq 10){160}else{110+$n}
  $marker.conditions=@(@{trigger=@{AbilityInfo=@{infos=@('Pending');mode='Any'}}
     properties=@{border_color=(Get-MarkerColor $pending)}})
 }
 $pack.elements+=$marker
}
# Reuse the same ten ability groups without changing the working Pending markers.
function Add-Flag($name,$key,$source,$threshold,$weapon,$flag){
 $filter=@{enabled=$true;player=@{combat=$null};map=@{category=@();ids=@();whitelist=$true}}
 if($weapon){$filter.player.weapons=@($weapon);$filter.player.weapon_mode='Any'}
 $conditions=@();$color=Get-MarkerColor $key
 if($flag){
  $color=Get-MarkerColor 122
  $conditions=@(@{trigger=@{AbilityInfo=@{infos=@($flag);mode='Any'}};properties=@{border_color=(Get-MarkerColor $key)}})
 }
 $pack.elements+=[ordered]@{name=$name;anchor='Parent';pos=@(0,6);opacity=1;filter=$filter;animation=$null
 trigger=(New-Trigger $source $threshold);type='Icon';icon='Empty';size=@(4,4);align='Center'
 tint=@(1,1,1,1);round=0;zoom=1;border_size=1;border_color=$color
 duration_bar=$false;duration_text=$false;stacks_text=$false;conditions=$conditions}
}
Add-Flag 'Quickness' 120 @{type='Buff';combatant='Player';ids=@(1187)} 'Present' $null $null
foreach($i in 1..10){Add-Flag "Range $i" 121 @{type='Ability';ids=$groups[$i]} 'Present' $null 'NoRange'}
Add-Flag 'Living target' 123 @{type='Health';combatant='Target'} @{Above=0} $null $null
$pack.elements[-1].trigger.threshold.amount_type='Percent'
# Only a ready-to-recharge transition counts. Ignore brief skill locks.
Add-Flag 'Swap ready' 124 @{type='SkillbarSlot';slot='WeaponSwap'} 'Present' $null $null
Add-Flag 'Swap cooldown' 125 @{type='SkillbarSlot';slot='WeaponSwap'} @{Between=@(2,15)} $null $null
$pack.elements[-1].trigger.threshold.amount_type='Duration'
$weapons=@('AxeMain','AxeOff','DaggerMain','DaggerOff','MaceMain','MaceOff','PistolMain','PistolOff','SwordMain','SwordOff','Scepter','Focus','Shield','Torch','Warhorn','Greatsword','Hammer','Longbow','Rifle','Shortbow','Staff','Spear')
foreach($i in 0..($weapons.Count-1)){Add-Flag $weapons[$i] (130+$i) @{type='Always'} 'Always' $weapons[$i] $null}
$json=$pack | ConvertTo-Json -Depth 20 -Compress
[IO.File]::WriteAllText("$PSScriptRoot\..\Cadence Link.json",$json)
$parts=for($i=0;$i -lt $json.Length;$i+=6000){'R"pack('+$json.Substring($i,[Math]::Min(6000,$json.Length-$i))+')pack"'}
$parts | Set-Content "$PSScriptRoot\Pack.inc" -Encoding utf8NoBOM


