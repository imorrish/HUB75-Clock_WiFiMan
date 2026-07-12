param(
  [string]$Location = "",
  [int]$TimeoutSec = 20,
  [string]$OutFile = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Convert-ToHub75LocationToken {
  param([string]$Value)

  if ([string]::IsNullOrWhiteSpace($Value)) {
    return ""
  }

  $token = [uri]::EscapeDataString($Value.Trim())
  # Match firmware behavior: comma is treated as safe.
  return $token.Replace('%2C', ',')
}

$locationToken = Convert-ToHub75LocationToken -Value $Location
$primaryUrl = if ([string]::IsNullOrWhiteSpace($locationToken)) {
  'https://wttr.in/?format=j2'
} else {
  "https://wttr.in/$locationToken`?format=j2"
}

$attemptUrls = @(
  $primaryUrl,
  'https://wttr.in/?format=j2',
  'https://wttr.is/?format=j2'
)

$headers = @{
  'Accept' = 'application/json'
  'User-Agent' = 'HUB75-Clock/1.0'
}

$rawJson = $null
$requestUrl = $null
$payload = $null

for ($attempt = 0; $attempt -lt $attemptUrls.Count; $attempt++) {
  $requestUrl = $attemptUrls[$attempt]
  try {
    $response = Invoke-WebRequest -Uri $requestUrl -Headers $headers -Method GET -MaximumRedirection 10 -TimeoutSec $TimeoutSec
    Write-Host ("wttr HTTP code={0} attempt={1}" -f [int]$response.StatusCode, $attempt)

    if ([int]$response.StatusCode -ne 200) {
      continue
    }

    $rawJson = $response.Content
    $payload = $rawJson | ConvertFrom-Json
    break
  }
  catch {
    Write-Host ("wttr HTTP transport error attempt={0} error={1}" -f $attempt, $_.Exception.Message)
  }
}

if (-not $payload) {
  throw 'Failed to fetch/parse wttr j2 data after all attempts.'
}

if (-not $payload.weather -or $payload.weather.Count -lt 1 -or -not $payload.current_condition -or $payload.current_condition.Count -lt 1) {
  throw 'j2 payload missing expected weather/current_condition blocks.'
}

$today = $payload.weather[0]
$current = $payload.current_condition[0]

Write-Host ("Weather dbg: url={0} mode=j2" -f $requestUrl)
Write-Host ("Today min/max C: {0}/{1}" -f $today.mintempC, $today.maxtempC)
Write-Host ("Current weatherCode: {0}" -f $current.weatherCode)
Write-Host ("Current wind: {0}{1}k" -f $current.winddir16Point, $current.windspeedKmph)

if (-not [string]::IsNullOrWhiteSpace($OutFile)) {
  $rawJson | Set-Content -Path $OutFile -Encoding UTF8
  Write-Host ("Saved raw JSON to {0}" -f $OutFile)
}

$payload
