echo off
rem ################## 仲人データコンバート ##################
rem COPR_D~1 LWS         8,717  00-12-07   0:31 copr_dan03.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o 0hon_01.lws "s/C:\\作業中\\ｌｗ\\tugu\\/\.\.\\/g" copr_d~1.lws

copy 0hon_01.lws 0hon.lws
lws2x -A 0hon.lws
sed -o hon.x "s/-1\.#IND00/0\.000000/g" 0hon.x

lws2x 0hon_01.lws
sed -o hon_01.x "s/-1\.#IND00/0\.000000/g" 0hon_01.x

copy hon.x ..\..\..\..\data\char\hon
copy hon_01.x ..\..\..\..\data\char\hon

cd ..
