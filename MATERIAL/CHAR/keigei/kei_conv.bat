echo off
rem ################## 鯨鯢データコンバート ##################
rem KEIGEI~1 LWS         3,767  00-12-25   1:27 keigei_danki.lws
rem KEIGEI~2 LWS         3,829  00-12-25   2:00 keigei_dmage.lws
rem KEIGEI~3 LWS         3,361  00-12-25   1:44 keigei_kogeki.lws
rem KEIGEI~4 LWS         2,546  00-12-25   1:15 keigei_nomal.lws
rem KEIGEI~5 LWS         3,966  00-12-25   2:15 keigei_wlk.lws

rem ################## テクスチャデータコピー
rem copy image\*.bmp object
rem copy image\*.bmp scenes

rem ################## ＬＷＳ→Ｘ データコンバート
cd scenes
sed -o kei_01.lws "s/C:\\作業中\\ｌｗ\\keigei/\.\./g" keigei~1.lws
sed -o kei_02.lws "s/C:\\作業中\\ｌｗ\\keigei/\.\./g" keigei~2.lws
sed -o kei_03.lws "s/C:\\作業中\\ｌｗ\\keigei/\.\./g" keigei~3.lws
sed -o kei_04.lws "s/C:\\作業中\\ｌｗ\\keigei/\.\./g" keigei~4.lws
sed -o kei_05.lws "s/C:\\作業中\\ｌｗ\\keigei/\.\./g" keigei~5.lws

copy kei_01.lws kei.lws
lws2x -A kei.lws

lws2x kei_01.lws
lws2x kei_02.lws
lws2x kei_03.lws
lws2x kei_04.lws
lws2x kei_05.lws

copy kei.x ..\..\..\..\data\char\kei
copy kei_01.x ..\..\..\..\data\char\kei
copy kei_02.x ..\..\..\..\data\char\kei
copy kei_03.x ..\..\..\..\data\char\kei
copy kei_04.x ..\..\..\..\data\char\kei
copy kei_05.x ..\..\..\..\data\char\kei

cd ..
