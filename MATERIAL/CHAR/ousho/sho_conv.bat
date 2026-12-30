echo off
rem ################## 香車データコンバート ##################
rem SHO_NO~1 LWS         1,403  01-02-10   6:16 sho_nomal.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o sho_01.lws "s/C:\\作業中\\ｌｗ\\ousho/\.\./g" sho_no~1.lws

copy sho_01.lws sho.lws
lws2x -A sho.lws

lws2x sho_01.lws

copy sho.x ..\..\..\..\data\char\sho
copy sho_01.x ..\..\..\..\data\char\sho

cd ..
