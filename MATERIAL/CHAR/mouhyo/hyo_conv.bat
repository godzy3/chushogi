echo off
rem ################## 香車データコンバート ##################
rem MOU_NO~1 LWS         1,452  01-02-22  11:21 mou_nomal.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o hyo_01.lws "s/C:\\作業中\\ｌｗ\\mouhyo/\.\./g" mou_no~1.lws

copy hyo_01.lws hyo.lws
lws2x -A hyo.lws

lws2x hyo_01.lws

copy hyo.x ..\..\..\..\data\char\hyo
copy hyo_01.x ..\..\..\..\data\char\hyo

cd ..
