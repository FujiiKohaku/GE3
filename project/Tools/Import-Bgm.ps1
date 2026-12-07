param(
    [Parameter(Mandatory)][string]$TitleMp3,
    [Parameter(Mandatory)][string]$GameplayMp3
)

$ErrorActionPreference = 'Stop'
$titleSource = (Resolve-Path -LiteralPath $TitleMp3).Path
$gameplaySource = (Resolve-Path -LiteralPath $GameplayMp3).Path
$outputDirectory = Join-Path $PSScriptRoot '../resources/Audio/Bgm'
$tracks = @{
    'title.bgm' = $titleSource
    'gameplay.bgm' = $gameplaySource
}

foreach ($track in $tracks.GetEnumerator()) {
    $source = [IO.File]::ReadAllBytes($track.Value)
    $aes = [Security.Cryptography.Aes]::Create()
    try {
        # Keep the format and key in sync with ReadBgmAsset in SoundManager.cpp.
        $aes.Key = [Text.Encoding]::ASCII.GetBytes('KohakuBgmAssets2026OpenTracksV1!')
        $aes.GenerateIV()
        $encryptor = $aes.CreateEncryptor()
        try {
            $ciphertext = $encryptor.TransformFinalBlock($source, 0, $source.Length)
        } finally {
            $encryptor.Dispose()
        }
        [IO.File]::WriteAllBytes((Join-Path $outputDirectory $track.Key), [byte[]]($aes.IV + $ciphertext))
    } finally {
        $aes.Dispose()
    }
}
