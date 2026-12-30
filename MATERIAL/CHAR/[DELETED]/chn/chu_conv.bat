echo off
rem ################## 仲人データコンバート ##################

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o 0chu_01.lws "s/C:\\作業中\\ｌｗ\\tugu\\/\.\.\\/g" copr_d~1.lws

copy 0chu_01.lws 0chu.lws
lws2x -A 0chu.lws
sed -o chu.x "s/-1\.#IND00/0\.000000/g" 0chu.x

lws2x 0chu_01.lws
sed -o chu_01.x "s/-1\.#IND00/0\.000000/g" 0chu_01.x

copy chu.x ..\..\..\..\data\char\chu
copy chu_01.x ..\..\..\..\data\char\chu

cd ..
