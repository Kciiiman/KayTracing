cd build || goto :error
cd windows || goto :error
cd bin || goto :error
KayTracer.exe || goto :error
cd ..
cd ..
cd ..

exit /b


:error
echo Failed with error #%errorlevel%.
exit /b %errorlevel%