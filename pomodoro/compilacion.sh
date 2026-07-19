#"/bin/bash

# Compilacion para Linux

dotnet publish pomodoro.csproj -c Release -r linux-x64 --self-contained true -p:PublishSingleFile=true -o Pomodoro

# Compilacion para Windows
