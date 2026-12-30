echo off
rem ################## 白駒キャラデータコンバート ##################
rem HAKUKU   LWS         5,693  00-06-21  20:38 hakuku.lws
rem HAKUKU~1 LWS         8,101  00-06-21  21:05 hakuku_danki.lws
rem HAKUKU~2 LWS        10,994  00-06-25   4:05 hakuku_dmage.lws
rem HAKUKU~3 LWS        12,571  00-06-25   4:34 hakuku_duwn.lws
rem HAKUKU~4 LWS        11,963  00-06-23  18:47 hakuku_ikaku.lws
rem HAKUKU~5 LWS        10,347  00-06-24   3:40 hakuku_kougeki.lws
rem HAKUKU~6 LWS         9,401  00-06-22   5:14 hakuku_run.lws
rem HAKUKU~7 LWS        11,228  00-06-23  21:08 hakuku_turn_180.lws
rem HAKUKU~8 LWS        10,302  00-06-23  20:45 hakuku_turn_l90.lws
rem HAKUKU~9 LWS        10,045  00-06-23  20:46 hakuku_turn_r90.lws
rem HAKUK~10 LWS         6,904  00-06-26  18:04 hakuku_unadare.lws
rem HAKUK~11 LWS         9,367  00-06-23  19:37 hakuku_wlk.lws


rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o hak_01.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku.lws
sed -o hak_02.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~1.lws
sed -o hak_03.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~2.lws
sed -o hak_04.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~3.lws
sed -o hak_05.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~4.lws
sed -o hak_06.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~5.lws
sed -o hak_07.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~6.lws
sed -o hak_08.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~7.lws
sed -o hak_09.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~8.lws
sed -o hak_10.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuku~9.lws
sed -o hak_11.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuk~10.lws
sed -o hak_12.lws "s/C:\\作業中\\ｌｗ\\hakuku/\.\./g" hakuk~11.lws

copy hak_01.lws hak.lws
lws2x -A hak.lws

lws2x hak_01.lws
lws2x hak_02.lws
lws2x hak_03.lws
lws2x hak_04.lws
lws2x hak_05.lws
lws2x hak_06.lws
lws2x hak_07.lws
lws2x hak_08.lws
lws2x hak_09.lws
lws2x hak_10.lws
lws2x hak_11.lws
lws2x hak_12.lws

copy hak.x ..\..\..\..\data\char\hak
copy hak_01.x ..\..\..\..\data\char\hak
copy hak_02.x ..\..\..\..\data\char\hak
copy hak_03.x ..\..\..\..\data\char\hak
copy hak_04.x ..\..\..\..\data\char\hak
copy hak_05.x ..\..\..\..\data\char\hak
copy hak_06.x ..\..\..\..\data\char\hak
copy hak_07.x ..\..\..\..\data\char\hak
copy hak_08.x ..\..\..\..\data\char\hak
copy hak_09.x ..\..\..\..\data\char\hak
copy hak_10.x ..\..\..\..\data\char\hak
copy hak_11.x ..\..\..\..\data\char\hak
copy hak_12.x ..\..\..\..\data\char\hak

cd ..
