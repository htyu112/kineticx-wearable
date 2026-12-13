#pragma once

#include "orientation.h"

// The wrist screens from the signed-off mockup:
//   A Home (upright) -> B Run picker (sideways, left/right wheel)
//   -> C ON YOUR MARKS (upright again) -> D Ready, 00.00 (after 1.5 s)
void uiBegin();
void uiOnOrientation(Orient o);
