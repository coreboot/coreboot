-- SPDX-License-Identifier: GPL-2.0-only

with HW.GFX.GMA;
with HW.GFX.GMA.Display_Probing;

use HW.GFX.GMA;
use HW.GFX.GMA.Display_Probing;

private package GMA.Mainboard is

   ports : constant Port_List :=
     (HDMI1,   -- Mini-HDMI on DDI B
      DP2,     -- Mini-DisplayPort on DDI C
      HDMI2,   -- Mini-DisplayPort (DP++) on DDI C
      others => Disabled);

end GMA.Mainboard;
