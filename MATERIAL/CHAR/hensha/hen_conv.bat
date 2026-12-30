echo off
rem ################## 香車データコンバート ##################
rem HEN_NO~1 LWS         1,910  01-01-28   5:00 hen_nomal.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o hen_01.lws "s/C:\\作業中\\ｌｗ\\hensha/\.\./g" hen_no~1.lws

copy hen_01.lws hen.lws
lws2x -A hen.lws

lws2x hen_01.lws

copy hen.x ..\..\..\..\data\char\hen
copy hen_01.x ..\..\..\..\data\char\hen

cd ..
