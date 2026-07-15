-- SPDX-License-Identifier: GPL-2.0-or-later

with HW.GFX.GMA;
with HW.GFX.GMA.Display_Probing;

use HW.GFX.GMA;
use HW.GFX.GMA.Display_Probing;

private package GMA.Mainboard is

   -- eDP internal panel; DDI B mini-DP/HDMI via PS8330B repeater;
   -- DDI C dock/onboard HDMI via PS8338B/PS8337B demux.
   ports : constant Port_List :=
     (eDP,
      DP1,
      DP2,
      HDMI1,
      HDMI2,
      others => Disabled);

end GMA.Mainboard;
