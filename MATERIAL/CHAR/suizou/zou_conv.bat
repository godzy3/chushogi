echo off

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o zou.lws "s/C:\\作業中\\ｌｗ\\suizou/\.\./g" zou_no~1.lws

lws2x -A zou.lws

copy zou.x ..\..\..\..\data\char\zou

cd ..
