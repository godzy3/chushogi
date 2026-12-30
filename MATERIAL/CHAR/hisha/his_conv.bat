echo off
rem ################## 香車データコンバート ##################
rem HISHA_~1 LWS         1,408  01-01-26   3:06 hisha_nomal.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o his_01.lws "s/C:\\作業中\\ｌｗ\\hisha/\.\./g" hisha_~1.lws

copy his_01.lws his.lws
lws2x -A his.lws

lws2x his_01.lws

copy his.x ..\..\..\..\data\char\his
copy his_01.x ..\..\..\..\data\char\his

cd ..
