echo off

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o tai.lws "s/C:\\作業中\\ｌｗ\\taisi/\.\./g" taisi_~1.lws

lws2x -A tai.lws

copy tai.x ..\..\..\..\data\char\tai

cd ..
