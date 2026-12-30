echo off
rem ################## 歩兵データコンバート ##################
rem HOHEI_~1 LWS         7,226  01-02-04   1:21 hohei_danki.lws
rem HOHEI_~2 LWS         6,926  00-03-02   3:23 hohei_furimuki_l135.lws
rem HOHEI_~3 LWS         6,926  00-03-02   3:22 hohei_furimuki_l180.lws
rem HOHEI_~4 LWS         6,932  00-03-02   3:14 hohei_furimuki_l45.lws
rem HOHEI_~5 LWS         6,932  00-03-02   3:13 hohei_furimuki_l90.lws
rem HOHEI_~6 LWS         6,931  00-03-02   3:24 hohei_furimuki_r135.lws
rem HOHEI_~7 LWS         6,931  00-03-02   3:18 hohei_furimuki_r180.lws
rem HOHEI_~8 LWS         6,930  00-03-02   3:15 hohei_furimuki_r45.lws
rem HOHEI_~9 LWS         6,930  00-03-02   3:13 hohei_furimuki_r90.lws
rem HOHEI~10 LWS         8,807  01-02-04   1:24 hohei_hokou.lws
rem HOHEI~11 LWS         3,962  00-03-02   0:33 hohei_kihon.lws
rem HOHEI~12 LWS         9,203  01-02-04   1:30 hohei_kougeki.lws
rem HOHEI~13 LWS         9,147  01-02-04   1:37 hohei_kurai.lws

rem ################## テクスチャデータコピー
copy image\*.bmp object
copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o huh_01.lws "s/C:\\作業中\\ｌｗ\\fuhyo/\.\./g" hohei_~1.lws
sed -o huh_02.lws "s/object\\/\.\.\\object\\/g" hohei_~2.lws
sed -o huh_03.lws "s/object\\/\.\.\\object\\/g" hohei_~3.lws
sed -o huh_04.lws "s/object\\/\.\.\\object\\/g" hohei_~4.lws
sed -o huh_05.lws "s/object\\/\.\.\\object\\/g" hohei_~5.lws
sed -o huh_06.lws "s/object\\/\.\.\\object\\/g" hohei_~6.lws
sed -o huh_07.lws "s/object\\/\.\.\\object\\/g" hohei_~7.lws
sed -o huh_08.lws "s/object\\/\.\.\\object\\/g" hohei_~8.lws
sed -o huh_19.lws "s/object\\/\.\.\\object\\/g" hohei_~9.lws
sed -o huh_10.lws "s/C:\\作業中\\ｌｗ\\fuhyo/\.\./g" hohei~10.lws
sed -o huh_11.lws "s/object\\/\.\.\\object\\/g" hohei~11.lws
sed -o huh_12.lws "s/C:\\作業中\\ｌｗ\\fuhyo/\.\./g" hohei~12.lws
sed -o huh_13.lws "s/C:\\作業中\\ｌｗ\\fuhyo/\.\./g" hohei~13.lws

copy huh_01.lws huh.lws
lws2x -A huh.lws

lws2x huh_01.lws
lws2x huh_02.lws
lws2x huh_03.lws
lws2x huh_04.lws
lws2x huh_05.lws
lws2x huh_06.lws
lws2x huh_07.lws
lws2x huh_08.lws
lws2x huh_09.lws
lws2x huh_10.lws
lws2x huh_11.lws
lws2x huh_12.lws
lws2x huh_13.lws

copy huh.x ..\..\..\..\data\char\huh
copy huh_01.x ..\..\..\..\data\char\huh
copy huh_02.x ..\..\..\..\data\char\huh
copy huh_03.x ..\..\..\..\data\char\huh
copy huh_04.x ..\..\..\..\data\char\huh
copy huh_05.x ..\..\..\..\data\char\huh
copy huh_06.x ..\..\..\..\data\char\huh
copy huh_07.x ..\..\..\..\data\char\huh
copy huh_08.x ..\..\..\..\data\char\huh
copy huh_09.x ..\..\..\..\data\char\huh
copy huh_10.x ..\..\..\..\data\char\huh
copy huh_11.x ..\..\..\..\data\char\huh
copy huh_12.x ..\..\..\..\data\char\huh
copy huh_13.x ..\..\..\..\data\char\huh

cd ..
