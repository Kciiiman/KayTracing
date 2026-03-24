cd build || goto :error
cd windows || goto :error

"D:\Program Files\VS\Community\MSBuild\Current\Bin\MSBuild.exe" KayTracer.sln /p:Configuration=Release || goto :error
cd ..
cd ..

exit /b


:error
echo Failed with error #%errorlevel%.
exit /b %errorlevel%