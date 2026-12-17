import Foundation

// Lightweight Open-Meteo sampler. Refreshes at most once every 45 minutes,
// uses a short timeout and silently falls back to clear on any failure.
final class WeatherSampler {
    static let interval: TimeInterval = 45 * 60
    static let timeout: TimeInterval = 4

    private let endpoint: URL
    private let session: URLSession
    private var lastAttempt: TimeInterval?
    private var inFlight = false
    private(set) var current: Weather = .clear

    init(latitude: Double = 31.2304, longitude: Double = 121.4737,
         session: URLSession = .shared) {
        self.session = session
        var components = URLComponents(string: "https://api.open-meteo.com/v1/forecast")!
        components.queryItems = [
            URLQueryItem(name: "latitude", value: String(latitude)),
            URLQueryItem(name: "longitude", value: String(longitude)),
            URLQueryItem(name: "current", value: "weather_code,wind_speed_10m")
        ]
        self.endpoint = components.url!
    }

    static func map(code: Int, windSpeed: Double) -> Weather {
        let wind = windSpeed.isFinite ? max(0, windSpeed) : 0
        if code == 45 || code == 48 { return .fog }
        if [71, 73, 75, 77, 85, 86].contains(code) { return .snow }
        if (51...67).contains(code) || (80...82).contains(code) || (95...99).contains(code) {
            return .rain
        }
        if wind >= 30 { return .windy }
        if (1...3).contains(code) { return .cloudy }
        return .clear
    }

    private struct Forecast: Decodable {
        struct Current: Decodable {
            let weather_code: Int
            let wind_speed_10m: Double
        }
        let current: Current
    }

    static func decode(_ data: Data) -> Weather? {
        guard let forecast = try? JSONDecoder().decode(Forecast.self, from: data) else { return nil }
        return map(code: forecast.current.weather_code, windSpeed: forecast.current.wind_speed_10m)
    }

    func refresh(at now: TimeInterval, completion: @escaping (Weather) -> Void) {
        guard !inFlight else { return }
        if let lastAttempt, now >= lastAttempt, now - lastAttempt < Self.interval { return }
        lastAttempt = now
        inFlight = true
        var request = URLRequest(url: endpoint)
        request.timeoutInterval = Self.timeout
        request.cachePolicy = .reloadIgnoringLocalCacheData
        session.dataTask(with: request) { [weak self] data, response, error in
            var next = Weather.clear
            if error == nil,
               let http = response as? HTTPURLResponse,
               (200..<300).contains(http.statusCode),
               let data,
               let decoded = Self.decode(data) {
                next = decoded
            }
            DispatchQueue.main.async {
                guard let self else { return }
                self.inFlight = false
                self.current = next
                completion(next)
            }
        }.resume()
    }
}
