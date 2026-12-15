@echo off
setlocal
rem Opens the branch TV display in the default browser.
rem For a real two-screen setup (desk dashboard + TV) run serve_website.bat
rem so both pages share the same local server origin.
start "" "%~dp0website\tv.html"
