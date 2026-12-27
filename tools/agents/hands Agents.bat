@echo off
cd /d "%~dp0"
where pyw >nul 2>nul && (start "" pyw -3 hands_agents.py & exit /b)
where pythonw >nul 2>nul && (start "" pythonw hands_agents.py & exit /b)
echo hands Agents needs Python 3. Get it from python.org, then open this file again.
pause
