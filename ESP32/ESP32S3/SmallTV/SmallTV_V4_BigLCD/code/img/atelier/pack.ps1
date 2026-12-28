# Run with Windows PowerShell from the project root. Assets are embedded by PlatformIO.
$ErrorActionPreference="Stop"
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition (Get-Content -Encoding UTF8 -Raw -LiteralPath "$PSScriptRoot/Pack.cs") -ReferencedAssemblies System.Drawing
[AtelierPack]::Run($PSScriptRoot)
