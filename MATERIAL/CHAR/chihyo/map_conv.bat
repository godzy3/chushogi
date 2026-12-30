echo off

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o map.lws "s/C:\\作業中\\ｌｗ\\chihyo/\.\./g" chihyo.lws

lws2x -B map.lws

copy map.x ..\..\..\..\data\char\map

cd ..
