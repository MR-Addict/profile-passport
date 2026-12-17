import Foundation

func weatherFixtures() {
    precondition(Weather.clear.rawValue == 0 && Weather.cloudy.rawValue == 1 &&
                 Weather.rain.rawValue == 2 && Weather.fog.rawValue == 3 &&
                 Weather.snow.rawValue == 4 && Weather.windy.rawValue == 5)
    precondition(WeatherSampler.map(code: 0, windSpeed: 5) == .clear)
    precondition(WeatherSampler.map(code: 1, windSpeed: 5) == .cloudy)
    precondition(WeatherSampler.map(code: 2, windSpeed: 5) == .cloudy)
    precondition(WeatherSampler.map(code: 3, windSpeed: 5) == .cloudy)
    precondition(WeatherSampler.map(code: 45, windSpeed: 5) == .fog)
    precondition(WeatherSampler.map(code: 48, windSpeed: 5) == .fog)
    for code in [51, 53, 55, 61, 63, 65, 67, 80, 81, 82, 95, 99] {
        precondition(WeatherSampler.map(code: code, windSpeed: 5) == .rain)
    }
    for code in [71, 73, 75, 77, 85, 86] {
        precondition(WeatherSampler.map(code: code, windSpeed: 5) == .snow)
    }
    precondition(WeatherSampler.map(code: 0, windSpeed: 30) == .windy)
    precondition(WeatherSampler.map(code: 2, windSpeed: 42.5) == .windy)
    precondition(WeatherSampler.map(code: 61, windSpeed: 80) == .rain)
    precondition(WeatherSampler.map(code: 45, windSpeed: 80) == .fog)
    precondition(WeatherSampler.map(code: 75, windSpeed: 80) == .snow)
    precondition(WeatherSampler.map(code: 0, windSpeed: .nan) == .clear)
    precondition(WeatherSampler.decode(Data(#"{"current":{"weather_code":3,"wind_speed_10m":12.5}}"#.utf8)) == .cloudy)
    precondition(WeatherSampler.decode(Data(#"{"current":{"weather_code":0,"wind_speed_10m":35}}"#.utf8)) == .windy)
    precondition(WeatherSampler.decode(Data("{}".utf8)) == nil)
    precondition(WeatherSampler.decode(Data("not json".utf8)) == nil)

    let quota = Quota(sampled: 1_770_000_000, windows: [
        QuotaWindow(minutes: 10080, remaining: 88, reset: 1_770_100_000)])
    let date = Date(timeIntervalSince1970: 1_770_000_000)
    let zone = TimeZone(secondsFromGMT: 8 * 3600)!
    var snapshot = Snapshot(presence: .working, active: 1, today: 2, quota: quota)
    let clear = "S2,1770000000,480,0,1,2,1770000000,10080,88,1770100000,0,-1,0"
    precondition(snapshot.line(at: date, zone: zone) == clear)
    snapshot.weather = .clear
    precondition(snapshot.line(at: date, zone: zone) == clear)
    snapshot.weather = .rain
    precondition(snapshot.line(at: date, zone: zone) == clear + ",2")
    snapshot.weather = .cloudy
    precondition(snapshot.line(at: date, zone: zone) == clear + ",1")
    snapshot.weather = .fog
    precondition(snapshot.line(at: date, zone: zone) == clear + ",3")
    snapshot.weather = .snow
    precondition(snapshot.line(at: date, zone: zone) == clear + ",4")
    snapshot.weather = .windy
    precondition(snapshot.line(at: date, zone: zone) == clear + ",5")
    print("PASS weather WMO mapping, Open-Meteo decoding and S2 weather wire encoding")
}
