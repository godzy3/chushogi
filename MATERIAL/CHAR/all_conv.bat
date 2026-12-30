echo off
rem ################# 全データコンバート ####################

cd chihyo
call map_conv.bat
cd ..

cd honou
call hon_conv.bat
cd ..

cd hakuku
call hak_conv.bat
cd ..

cd fuhyo
call huh_conv.bat
cd ..

cd keigei
call kei_conv.bat
cd ..

cd kyusha
call kyo_conv.bat
cd ..

cd ryume
call uma_conv.bat
cd ..

cd suizou
call zou_conv.bat
cd ..

cd hensha
call hen_conv.bat
cd ..

cd hisha
call his_conv.bat
cd ..

cd kakugyo
call kak_conv.bat
cd ..

cd taisi
call tai_conv.bat
cd ..

cd ousho
call sho_conv.bat
cd ..

cd mouhyo
call hyo_conv.bat
cd ..
