echo off
rem ################## 香車データコンバート ##################
rem KAKU_N~1 LWS         1,401  01-01-30   2:41 kaku_nomal.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o kak_01.lws "s/C:\\作業中\\ｌｗ\\kakugyo/\.\./g" kaku_n~1.lws

copy kak_01.lws kak.lws
lws2x -A kak.lws

lws2x kak_01.lws

copy kak.x ..\..\..\..\data\char\kak
copy kak_01.x ..\..\..\..\data\char\kak

cd ..
