| Preserve the existing advanced-settings check_SummonItems entry for both classes.
SUB check_SummonItems
  /if (${Me.Class.ShortName.Equal[CLR]}) /call check_ClericSummonItems
  /if (${Me.Class.ShortName.Equal[MAG]}) /call check_MagicianSummonItems
/return
