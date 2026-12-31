@echo off

rem ============================================================
rem  MERGE PR ORCASLICER - stato aggiornato al 2026-12-31
rem  MERGED   = unita nel repo ufficiale -> riga commentata
rem  CLOSED   = chiusa senza merge      -> riga commentata
rem  OPEN     = ancora aperta           -> attiva
rem ============================================================

@REM echo --- #15522 ^| CLOSED ^| Make the seam corner snapping angle configurable ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/15522/head
@REM git merge FETCH_HEAD --no-edit
@REM pause

@REM echo --- #11879 ^| CLOSED ^| QoL - variable layer - height limit ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/11879/head
@REM git merge FETCH_HEAD --no-edit
@REM pause

echo --- #12113 ^| OPEN ^| Feature: Thumbnails with bed ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/12113/head
git merge FETCH_HEAD --no-edit
pause

echo --- #13824 ^| OPEN ^| Add 'brim layers' setting ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/13824/head
git merge FETCH_HEAD --no-edit
pause

echo --- #14928 ^| OPEN ^| Toggle settings for disabled features (skirt, brim, support) to show more of others tab ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/14928/head
git merge FETCH_HEAD --no-edit
pause

@REM echo --- #15446 ^| MERGED ^| Feature: Overhang percentage and degree previews ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/15446/head
@REM git merge FETCH_HEAD --no-edit
@REM pause

echo --- #14026 ^| OPEN ^| Add "Center/custom point" seam position ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/14026/head
git merge FETCH_HEAD --no-edit
pause

echo --- #15702 ^| OPEN ^| Allow opening double clicked files in existing OrcaSlicer instance while also allowing to open a new instance ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/15702/head
git merge FETCH_HEAD --no-edit
git apply "D:\Users\PC\Documents\GitHub\instance.patch"
git commit -am "Always open G-code files in a new instance" --no-verify
pause

@REM echo --- #18592 ^| MERGED ^| Add pauses and filament changes inside a layer from the Preview's moves slider ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/18592/head
@REM git merge FETCH_HEAD --no-edit
@REM pause

echo --- #18527 ^| OPEN ^| Feature: Overhang speed model ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/18527/head
git merge FETCH_HEAD --no-edit
pause

@REM echo --- #18593 ^| MERGED ^| Shift staggered inner seams with the wall print order ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/18593/head
@REM git merge FETCH_HEAD --no-edit
@REM pause

echo --- #13679 ^| OPEN ^| Scaling fixes ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/13679/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17093 ^| OPEN ^| ENH: Add "Consistent surface" slowdown logic for layer cooling ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17093/head
git merge FETCH_HEAD --no-edit
pause

echo --- #16826 ^| OPEN ^| ENH: Add short travel acceleration and Consistent surface cooling logic for VFA reduction ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/16826/head
git merge FETCH_HEAD --no-edit
pause

echo --- #15011 ^| OPEN ^| A modifier inside a part gets no walls of its own ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/15011/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17513 ^| OPEN ^| fix: run post-processing in place after slicing for every printer profile ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17513/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17026 ^| OPEN ^| Add ironing flow calibration ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17026/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17611 ^| OPEN ^| Fix "Avoid crossing walls" skipped on the first travel of each layer ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17611/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17696 ^| OPEN ^| «Preview workspace redesign: CanvasUi panels, new legend, rails and navigator cube ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17696/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17412 ^| OPEN ^| External bridge fan control ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17412/head
git merge FETCH_HEAD --no-edit
pause

@REM echo --- #17236 ^| MERGED ^| Optimize RSS RAM during idle and slicing pipelines, eliminate memory retention ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17236/head
@REM git merge FETCH_HEAD --no-edit
@REM pause

echo --- #17212 ^| OPEN ^| feat: Add optional extra wall overlap for Arachne overhangs ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17212/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17018 ^| OPEN ^| ENH: Modification of the layer under of top surface to ensure of the perimeters strength ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17018/head
git merge FETCH_HEAD --no-edit
pause

echo --- #17881 ^| OPEN ^| "Bridge anchor walls" option to anchor bridges over more walls ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/17881/head
git merge FETCH_HEAD --no-edit
pause

echo --- #18708 ^| OPEN ^| Tango Wall Generator ---
git fetch https://github.com/SoftFever/OrcaSlicer.git pull/18708/head
git merge FETCH_HEAD --no-edit
pause

@REM echo --- #18756 ^| MERGED ^| Arachne: add "Sharp inner corners" to avoid tiny loops where thin walls meet ---
@REM git fetch https://github.com/SoftFever/OrcaSlicer.git pull/18756/head
@REM git merge FETCH_HEAD --no-edit
@REM pause


D:\Users\PC\Documents\GitHub\OrcaSlicer\build_win.bat -s -l -x -i -j 22
