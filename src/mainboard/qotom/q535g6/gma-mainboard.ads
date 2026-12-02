-- SPDX-License-Identifier: GPL-2.0-or-later

with HW.GFX.GMA;
with HW.GFX.GMA.Display_Probing;

use HW.GFX.GMA;
use HW.GFX.GMA.Display_Probing;

private package GMA.Mainboard is

   -- DDI-C: rear HDMI port
   ports : constant Port_List :=
     (HDMI2,
      others => Disabled);

end GMA.Mainboard;
