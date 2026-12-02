# Generates real Bangla (first) + English (second) Female PA .mp3 clips for all 16 MRT Line-6 stations.
$ErrorActionPreference = "Stop"
$dir = "E:\University\Computer Graphics Lab Work\dhaka-metrorail-3d\assets\audio\announcements"
New-Item -ItemType Directory -Force -Path $dir | Out-Null

$stations = @(
    @{ id="01"; en="Uttara North";           bn="উত্তরা উত্তর" },
    @{ id="02"; en="Uttara Center";          bn="উত্তরা সেন্টার" },
    @{ id="03"; en="Uttara South";           bn="উত্তরা দক্ষিণ" },
    @{ id="04"; en="Pallabi";                bn="পল্লবী" },
    @{ id="05"; en="Mirpur 11";              bn="মিরপুর এগারো" },
    @{ id="06"; en="Mirpur 10";              bn="মিরপুর দশ" },
    @{ id="07"; en="Kazipara";               bn="কাজীপাড়া" },
    @{ id="08"; en="Shewrapara";             bn="শেওড়াপাড়া" },
    @{ id="09"; en="Agargaon";               bn="আগারগাঁও" },
    @{ id="10"; en="Bijoy Sarani";           bn="বিজয় সরণি" },
    @{ id="11"; en="Farmgate";               bn="ফার্মগেট" },
    @{ id="12"; en="Karwan Bazar";           bn="কারওয়ান বাজার" },
    @{ id="13"; en="Shahbag";                bn="শাহবাগ" },
    @{ id="14"; en="Dhaka University";       bn="ঢাকা বিশ্ববিদ্যালয়" },
    @{ id="15"; en="Bangladesh Secretariat"; bn="বাংলাদেশ সচিবালয়" },
    @{ id="16"; en="Motijheel";              bn="মতিঝিল" }
)

function Make-BilingualMp3($outPath, $bnText, $enText) {
    if (Test-Path $outPath) { return }
    $uBn = "https://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=bn&q=" + [uri]::EscapeDataString($bnText)
    $uEn = "https://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=en&q=" + [uri]::EscapeDataString($enText)
    $b1 = (Invoke-WebRequest -UseBasicParsing -Uri $uBn).Content
    $b2 = (Invoke-WebRequest -UseBasicParsing -Uri $uEn).Content
    [System.IO.File]::WriteAllBytes($outPath, ($b1 + $b2))
}

Make-BilingualMp3 "$dir\doors_closing.mp3" `
    "দরজা বন্ধ হচ্ছে। দয়া করে দরজা থেকে দূরে দাঁড়ান।" `
    "Doors are closing. Please stand clear of the doors."

foreach ($s in $stations) {
    $id = $s.id; $en = $s.en; $bn = $s.bn
    Make-BilingualMp3 "$dir\next_south_$id.mp3" `
        "এই ট্রেনটি মতিঝিল অভিমুখে যাবে। পরবর্তী স্টেশন, $bn।" `
        "This train is bound for Motijheel. Next station, $en."
    Make-BilingualMp3 "$dir\next_north_$id.mp3" `
        "এই ট্রেনটি উত্তরা উত্তর অভিমুখে যাবে। পরবর্তী স্টেশন, $bn।" `
        "This train is bound for Uttara North. Next station, $en."
    Make-BilingualMp3 "$dir\arrive_$id.mp3" `
        "আমরা এখন $bn স্টেশনে পৌঁছে গেছি। দয়া করে দরজার ফাঁকা জায়গা খেয়াল রাখুন।" `
        "We are now arriving at $en. Please mind the gap."
}

$count = (Get-ChildItem "$dir\*.mp3").Count
Write-Output "Generated $count real Bangla+English Female PA .mp3 files in $dir"
