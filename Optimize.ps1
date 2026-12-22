param([Parameter(Mandatory=$true)][string]$Video,[string]$Output)
$ErrorActionPreference='Stop'
$inputFile=Get-Item -LiteralPath $Video
if(!$Output){$Output=Join-Path $inputFile.DirectoryName ($inputFile.BaseName+'-LiteWall.mp4')}
$ffmpeg=(Get-Command ffmpeg.exe -CommandType Application | Select-Object -First 1).Source
& $ffmpeg -nostdin -v error -n -i $inputFile.FullName -map 0:v:0 -an -vf "scale=w='min(1920,iw)':h='min(1080,ih)':force_original_aspect_ratio=decrease:force_divisible_by=2:flags=lanczos" -fpsmax 30 -c:v libx264 -threads 4 -preset veryfast -crf 18 -pix_fmt yuv420p -movflags +faststart $Output
if($LASTEXITCODE -ne 0){throw 'Conversion failed. Check the source, FFmpeg installation and output path.'}
Get-Item -LiteralPath $Output
