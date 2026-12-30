echo off
rem ################## 香車データコンバート ##################
rem KOUSHA~1 LWS         1,915  01-01-08   4:39 kousha_nomal.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o kyo_01.lws "s/C:\\作業中\\ｌｗ\\kousha/\.\./g" kousha~1.lws

copy kyo_01.lws kyo.lws
lws2x -A kyo.lws

lws2x kyo_01.lws

copy kyo.x ..\..\..\..\data\char\kyo
copy kyo_01.x ..\..\..\..\data\char\kyo

cd ..
