# Minimal static web server for the SmartBank demo.
# Uses only built-in .NET classes, so no Python or Node is required.
# Usage:  powershell -ExecutionPolicy Bypass -File serve_website.ps1 -Port 8080

param(
    [int]$Port = 8080
)

$ErrorActionPreference = 'Stop'

$root = Join-Path $PSScriptRoot 'website'
if (-not (Test-Path -LiteralPath $root -PathType Container)) {
    Write-Host "[ERROR] Website folder not found: $root"
    exit 1
}

$rootFull = [System.IO.Path]::GetFullPath($root)
$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add("http://localhost:$Port/")

try {
    $listener.Start()
} catch {
    Write-Host "[ERROR] Could not start the server on port $Port."
    Write-Host "        $($_.Exception.Message)"
    Write-Host "        Try a different port: serve_website.bat 8090"
    exit 1
}

$mime = @{
    '.html' = 'text/html; charset=utf-8'
    '.css'  = 'text/css; charset=utf-8'
    '.js'   = 'application/javascript; charset=utf-8'
    '.json' = 'application/json; charset=utf-8'
    '.svg'  = 'image/svg+xml'
    '.png'  = 'image/png'
    '.jpg'  = 'image/jpeg'
    '.ico'  = 'image/x-icon'
    '.woff' = 'font/woff'
    '.woff2' = 'font/woff2'
}

function Send-Text {
    param($Response, [int]$Status, [string]$Text)
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($Text)
    $Response.StatusCode = $Status
    $Response.ContentType = 'text/plain; charset=utf-8'
    $Response.ContentLength64 = $bytes.Length
    $Response.OutputStream.Write($bytes, 0, $bytes.Length)
    $Response.Close()
}

Write-Host ''
Write-Host '  SmartBank website server'
Write-Host "  Desk dashboard : http://localhost:$Port/index.html"
Write-Host "  TV display     : http://localhost:$Port/tv.html"
Write-Host ''
Write-Host '  Keep this window open. Press Ctrl+C to stop.'
Write-Host ''

while ($listener.IsListening) {
    try {
        $context = $listener.GetContext()
    } catch {
        break
    }

    $response = $context.Response

    try {
        $relative = [System.Uri]::UnescapeDataString($context.Request.Url.AbsolutePath)
        $relative = $relative.TrimStart('/')
        if ([string]::IsNullOrWhiteSpace($relative)) {
            $relative = 'index.html'
        }

        $candidate = [System.IO.Path]::GetFullPath((Join-Path $root $relative))

        if (-not $candidate.StartsWith($rootFull, [System.StringComparison]::OrdinalIgnoreCase)) {
            Send-Text $response 403 'Forbidden'
            continue
        }

        if (-not (Test-Path -LiteralPath $candidate -PathType Leaf)) {
            Send-Text $response 404 'Not found'
            continue
        }

        $bytes = [System.IO.File]::ReadAllBytes($candidate)
        $extension = [System.IO.Path]::GetExtension($candidate).ToLowerInvariant()

        if ($mime.ContainsKey($extension)) {
            $response.ContentType = $mime[$extension]
        } else {
            $response.ContentType = 'application/octet-stream'
        }

        $response.Headers.Add('Cache-Control', 'no-store')
        $response.ContentLength64 = $bytes.Length
        $response.OutputStream.Write($bytes, 0, $bytes.Length)
        $response.Close()
    } catch {
        try {
            $response.StatusCode = 500
            $response.Close()
        } catch {
            # client disconnected
        }
    }
}

$listener.Stop()
Write-Host 'Server stopped.'
