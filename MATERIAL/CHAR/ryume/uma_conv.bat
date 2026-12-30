echo off

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd object
copy ryuma_all.lwo uma.lwo
lws2x uma.lwo

copy uma.x ..\..\..\..\data\char\uma

cd ..
