$now=[datetime]::UtcNow
"#define STARTYEAR $($now.Year)`n#define STARTSEC $([math]::Floor(($now-[datetime]::new($now.Year,1,1)).TotalSeconds))"|Set-Content clockbuild.h -Encoding ascii
